#include "Modules/ModuleManager.h"
#include "Features/IModularFeatures.h"
#include "ILiveLinkClient.h"
#include "ILiveLinkSource.h"
#include "Roles/LiveLinkBasicRole.h"
#include "Roles/LiveLinkBasicTypes.h"
#include "Containers/Ticker.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SWindow.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Framework/Docking/TabManager.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Editor.h"
#include "Components/SkeletalMeshComponent.h"
#include "UObject/UObjectIterator.h"
#include "Animation/AnimInstance.h"
#include "ToolMenus.h"
#include "HAL/IConsoleManager.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Misc/FileHelper.h"
#include "CurveNames.h"
#include "AnimNode_LiveLinkPose.h"
#include "UObject/UnrealType.h"
#include "EngineUtils.h"
#include "Engine/Selection.h"
#include "Widgets/Views/SListView.h"

namespace FaceInspector {
static ILiveLinkClient* Client(){auto& F=IModularFeatures::Get();return F.IsModularFeatureAvailable(ILiveLinkClient::ModularFeatureName)?&F.GetModularFeature<ILiveLinkClient>(ILiveLinkClient::ModularFeatureName):nullptr;}
class FTestSource final : public ILiveLinkSource {
public:
 ILiveLinkClient* C=nullptr;FGuid Id;FName Subject;TArray<float> Values;bool Running=true;
 explicit FTestSource(FName N):Subject(N){Values.Init(0.f,52);}
 void ReceiveClient(ILiveLinkClient* In,FGuid Guid) override {
  C=In;Id=Guid;FLiveLinkStaticDataStruct S(FLiveLinkBaseStaticData::StaticStruct());
  for(const TCHAR* N:CurveNames)S.Cast<FLiveLinkBaseStaticData>()->PropertyNames.Add(FName(N));
  C->PushSubjectStaticData_AnyThread(FLiveLinkSubjectKey(Id,Subject),ULiveLinkBasicRole::StaticClass(),MoveTemp(S));Push();
 }
 void InitializeSettings(ULiveLinkSourceSettings* S) override {S->Mode=ELiveLinkSourceMode::Latest;S->BufferSettings.LatestOffset=0;}
 void Push(){if(!C||!Running)return;FLiveLinkFrameDataStruct F(FLiveLinkBaseFrameData::StaticStruct());auto* D=F.Cast<FLiveLinkBaseFrameData>();D->WorldTime=FPlatformTime::Seconds();D->PropertyValues=Values;D->MetaData.StringMetaData.Add(TEXT("FaceCapInspector"),TEXT("TEST - not camera input"));C->PushSubjectFrameData_AnyThread(FLiveLinkSubjectKey(Id,Subject),MoveTemp(F));}
 bool IsSourceStillValid() const override{return Running;}
 bool RequestSourceShutdown() override{Running=false;return true;}
 FText GetSourceType() const override{return FText::FromString(TEXT("FaceCap ARKit 52 TEST"));}
 FText GetSourceMachineName() const override{return FText::FromString(TEXT("Local inspector"));}
 FText GetSourceStatus() const override{return FText::FromString(Running?TEXT("TEST OVERRIDE ACTIVE"):TEXT("Stopped"));}
};
static TSharedPtr<FTestSource> Source;
static TArray<TPair<FLiveLinkSubjectKey,bool>> Previous;
static TMap<TWeakObjectPtr<USkeletalMeshComponent>,bool> Preview;
static FName Subject(TEXT("FaceCapInspector_Test")),FilterSubject(TEXT("cam02"));
static bool Active=false,Mixed=false,LiveMode=false;
static int32 Selection=17;
static float Pending=1.f;
static FString Status=TEXT("未啟用測試；角色使用原本 Live Link。"),Applied=TEXT("尚未套用");
static TWeakPtr<SDockTab> DockTab;
static const FName TabId(TEXT("FaceCap.ARKit52Inspector"));
static TSharedPtr<SComboBox<TSharedPtr<FString>>> Combo;
static TArray<TSharedPtr<FString>> Options;
static FTSTicker::FDelegateHandle TickHandle;


struct FActorEntry {FString Key,Label;bool Included=true;};
struct FRoute {TWeakObjectPtr<UAnimInstance> Anim;TWeakObjectPtr<USkeletalMeshComponent> Component;FName Property;FLiveLinkSubjectName Original;};
static TArray<TSharedPtr<FActorEntry>> Actors;
static TArray<FRoute> Routes;
static TSharedPtr<SListView<TSharedPtr<FActorEntry>>> ActorList;
static bool AutoAdd=false;
static UWorld* CurrentWorld(){return GEditor?(GEditor->PlayWorld?GEditor->PlayWorld.Get():GEditor->GetEditorWorldContext().World()):nullptr;}
static FString ActorKey(AActor* A){return UWorld::RemovePIEPrefix(A->GetOutermost()->GetName())+TEXT(":")+A->GetName();}
static bool Included(AActor* A){if(!IsValid(A))return false;const FString K=ActorKey(A);return Actors.ContainsByPredicate([&](const auto& E){return E->Key==K&&E->Included;});}
static FAnimNode_LiveLinkPose* Node(UAnimInstance* A,FName P){auto* Prop=FindFProperty<FStructProperty>(A->GetClass(),P);return Prop&&Prop->Struct==FAnimNode_LiveLinkPose::StaticStruct()?Prop->ContainerPtrToValuePtr<FAnimNode_LiveLinkPose>(A):nullptr;}
static bool Supports(AActor* A){TArray<USkeletalMeshComponent*> Comps;A->GetComponents(Comps);for(auto* C:Comps)if(auto* Anim=C->GetAnimInstance()){
 C->HandleExistingParallelEvaluationTask(true,true);
 for(TFieldIterator<FStructProperty> I(Anim->GetClass());I;++I)if(I->Struct==FAnimNode_LiveLinkPose::StaticStruct()){
 auto* N=I->ContainerPtrToValuePtr<FAnimNode_LiveLinkPose>(Anim);if(N->LiveLinkSubjectName.Name==FilterSubject||N->LiveLinkSubjectName.Name==Subject)return true;}}
 return false;}
static void AddActor(AActor* A){if(!A||!Supports(A))return;const FString K=ActorKey(A);if(!Actors.ContainsByPredicate([&](const auto& E){return E->Key==K;})){auto E=MakeShared<FActorEntry>();E->Key=K;E->Label=A->GetActorLabel();Actors.Add(E);if(ActorList)ActorList->RequestListRefresh();}}
static void Discover(){if(auto* W=CurrentWorld())for(TActorIterator<AActor> I(W);I;++I)AddActor(*I);}
static void RefreshPreview(){
 if(AutoAdd)Discover();
 // Restore removed actors immediately, including their editor preview flags.
 for(int32 I=Routes.Num()-1;I>=0;--I){auto& R=Routes[I];auto* A=R.Anim.Get();auto* C=R.Component.Get();if(!A||!C||!Included(C->GetOwner())||C->GetWorld()!=CurrentWorld()){
 if(A&&C){C->HandleExistingParallelEvaluationTask(true,true);if(auto* N=Node(A,R.Property))N->LiveLinkSubjectName=R.Original;}Routes.RemoveAt(I);}}
 for(auto I=Preview.CreateIterator();I;++I){auto* C=I.Key().Get();if(!C||!Included(C->GetOwner())||C->GetWorld()!=CurrentWorld()){if(C)C->SetUpdateAnimationInEditor(I.Value());I.RemoveCurrent();}}
 if(auto* W=CurrentWorld())for(TActorIterator<AActor> I(W);I;++I){auto* A=*I;if(!Included(A))continue;TArray<USkeletalMeshComponent*> Comps;A->GetComponents(Comps);
 for(auto* C:Comps)if(auto* Anim=C->GetAnimInstance()){
 C->HandleExistingParallelEvaluationTask(true,true);bool Matched=false;
 for(TFieldIterator<FStructProperty> P(Anim->GetClass());P;++P)if(P->Struct==FAnimNode_LiveLinkPose::StaticStruct()){
 auto* N=P->ContainerPtrToValuePtr<FAnimNode_LiveLinkPose>(Anim);auto* Existing=Routes.FindByPredicate([&](const FRoute& R){return R.Anim==Anim&&R.Property==P->GetFName();});
 if(!Existing&&N->LiveLinkSubjectName.Name==FilterSubject){Routes.Add({Anim,C,P->GetFName(),N->LiveLinkSubjectName});Existing=&Routes.Last();}
 if(Existing){N->LiveLinkSubjectName=FLiveLinkSubjectName(Subject);Matched=true;}}
 if(Matched&&W->WorldType==EWorldType::Editor&&!Preview.Contains(C)){Preview.Add(C,C->GetUpdateAnimationInEditor());C->SetUpdateAnimationInEditor(true);}
 }}
}
static void Restore(){
 Active=false;LiveMode=false;
 for(auto& R:Routes)if(auto* C=R.Component.Get())if(auto* A=R.Anim.Get()){C->HandleExistingParallelEvaluationTask(true,true);if(auto* N=Node(A,R.Property))N->LiveLinkSubjectName=R.Original;}
 Routes.Reset();for(auto& P:Preview)if(auto* C=P.Key.Get())C->SetUpdateAnimationInEditor(P.Value);Preview.Reset();
 if(auto* C=Client())if(Source){Source->Running=false;C->RemoveSource(Source->Id);}Source.Reset();Previous.Reset();
 Status=TEXT("已停止測試；清單角色恢復原本來源，清單外角色未受影響。");Applied=TEXT("尚未套用");if(GEditor)GEditor->RedrawAllViewports();
}
static bool Start(){
 if(Active)return true;auto* C=Client();if(!C){Status=TEXT("Live Link 未啟用。");return false;}
 if(!Actors.ContainsByPredicate([](const auto& E){return E->Included;})){Status=TEXT("影響清單是空的，請先加入 Actor。");return false;}
 Subject=FName(*(TEXT("FaceCapInspector_")+FGuid::NewGuid().ToString(EGuidFormats::Digits)));Source=MakeShared<FTestSource>(Subject);C->AddSource(Source);Active=true;RefreshPreview();Status=TEXT("測試中：僅影響清單內 Actor；其他角色維持即時輸入。");return true;
}
static bool Apply(int32 I,float V,bool Keep){
 if(I<0||I>=52||!FMath::IsFinite(V)||V<0||V>1)return false;
 if(!Start())return false;
 if(!Keep)Source->Values.Init(0.f,52);
 Source->Values[I]=V;Selection=I;Pending=V;Source->Push();
 Applied=FString::Printf(TEXT("已套用 %s = %.3f%s"),CurveNames[I],V,Keep?TEXT("（保留其他係數）"):TEXT("（其餘 51 項 = 0）"));return true;
}
static void ChangeWeight(float V){if(!FMath::IsFinite(V))return;Pending=FMath::Clamp(V,0.f,1.f);if(LiveMode)Apply(Selection,Pending,Mixed);}
static void ChangeSelection(int32 I){if(I<0||I>=52)return;Selection=I;if(LiveMode)Apply(Selection,Pending,Mixed);}
static void SetLiveMode(bool Enabled){LiveMode=Enabled;if(LiveMode)Apply(Selection,Pending,Mixed);}
static bool Tick(float){
 if(Active){if(!Source||!Source->Running){Restore();return true;}if(auto* C=Client()){
  Source->Push();RefreshPreview();
  if(GEditor)GEditor->RedrawAllViewports();
 }}return true;
}
static void Step(int32 D){Selection=(Selection+D+52)%52;if(Combo)Combo->SetSelectedItem(Options[Selection]);Apply(Selection,Pending,Mixed);}
static TSharedRef<SDockTab> SpawnTab(const FSpawnTabArgs&){
 if(Actors.IsEmpty())Discover();
 if(Options.IsEmpty())for(int32 I=0;I<52;I++)Options.Add(MakeShared<FString>(FString::Printf(TEXT("%02d  %s"),I+1,CurveNames[I])));
 auto W=SNew(SDockTab).TabRole(ETabRole::NomadTab).Label(FText::FromString(TEXT("FaceCap ARKit 52")));
 DockTab=W;W->SetOnTabClosed(SDockTab::FOnTabClosedCallback::CreateLambda([](TSharedRef<SDockTab>){Restore();Combo.Reset();ActorList.Reset();DockTab.Reset();}));
 W->SetContent(SNew(SScrollBox)+SScrollBox::Slot()[SNew(SVerticalBox)
 +SVerticalBox::Slot().AutoHeight().Padding(16,12)[SNew(STextBlock).Text(FText::FromString(TEXT("ARKit Blendshape 檢視器（52 項）"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",18))]
 +SVerticalBox::Slot().AutoHeight().Padding(16,4)[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(TEXT("選擇係數與 0–1 權重後按「套用」。僅影響清單內角色；KiteBoy 保留原動畫／PoseAsset 流程。")))]
 +SVerticalBox::Slot().AutoHeight().Padding(16,4)[SNew(SHorizontalBox)
  +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Text(FText::FromString(TEXT("原始臉部 Subject：")))]
  +SHorizontalBox::Slot().FillWidth(1)[SNew(SEditableTextBox).Text_Lambda([]{return FText::FromName(FilterSubject);}).IsEnabled_Lambda([]{return !Active;}).OnTextCommitted_Lambda([](const FText& T,ETextCommit::Type){FString S=T.ToString().TrimStartAndEnd();if(!S.IsEmpty())FilterSubject=FName(*S);})]]

 +SVerticalBox::Slot().AutoHeight().Padding(16,6)[SNew(SHorizontalBox)
  +SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Text_Lambda([]{return FText::FromString(FString::Printf(TEXT("影響 Actor 清單（%d 個；勾選才處理）"),Actors.Num()));})]
  +SHorizontalBox::Slot().AutoWidth()[SNew(SCheckBox).IsChecked_Lambda([]{return AutoAdd?ECheckBoxState::Checked:ECheckBoxState::Unchecked;}).OnCheckStateChanged_Lambda([](ECheckBoxState V){AutoAdd=V==ECheckBoxState::Checked;})[SNew(STextBlock).Text(FText::FromString(TEXT("自動加入新角色")))]]]
 +SVerticalBox::Slot().AutoHeight().Padding(16,3)[SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(8,4))
  +SWrapBox::Slot()[SNew(SButton).Text(FText::FromString(TEXT("自動加入場景角色"))).OnClicked_Lambda([]{Discover();if(Active)RefreshPreview();return FReply::Handled();})]
  +SWrapBox::Slot()[SNew(SButton).Text(FText::FromString(TEXT("加入 UE 選取 Actor"))).OnClicked_Lambda([]{if(GEditor)for(FSelectionIterator I(*GEditor->GetSelectedActors());I;++I)if(auto* A=Cast<AActor>(*I))AddActor(A);if(Active)RefreshPreview();return FReply::Handled();})]
  +SWrapBox::Slot()[SNew(SButton).Text(FText::FromString(TEXT("清空清單"))).OnClicked_Lambda([]{AutoAdd=false;Actors.Reset();if(ActorList)ActorList->RequestListRefresh();if(Active)RefreshPreview();return FReply::Handled();})]]
 +SVerticalBox::Slot().AutoHeight().Padding(16,4)[SNew(SBox).HeightOverride(180)[SAssignNew(ActorList,SListView<TSharedPtr<FActorEntry>>).ListItemsSource(&Actors).SelectionMode(ESelectionMode::None)
  .OnGenerateRow_Lambda([](TSharedPtr<FActorEntry> E,const TSharedRef<STableViewBase>& Owner){return SNew(STableRow<TSharedPtr<FActorEntry>>,Owner)[SNew(SHorizontalBox)
   +SHorizontalBox::Slot().FillWidth(1)[SNew(SCheckBox).IsChecked_Lambda([E]{return E->Included?ECheckBoxState::Checked:ECheckBoxState::Unchecked;}).OnCheckStateChanged_Lambda([E](ECheckBoxState V){E->Included=V==ECheckBoxState::Checked;if(Active)RefreshPreview();})[SNew(STextBlock).Text(FText::FromString(E->Label)).ToolTipText(FText::FromString(E->Key))]]
   +SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("移除"))).OnClicked_Lambda([E]{AutoAdd=false;Actors.Remove(E);if(ActorList)ActorList->RequestListRefresh();if(Active)RefreshPreview();return FReply::Handled();})]];})]]
 +SVerticalBox::Slot().AutoHeight().Padding(16,10)[SAssignNew(Combo,SComboBox<TSharedPtr<FString>>).OptionsSource(&Options).InitiallySelectedItem(Options[Selection])
  .OnGenerateWidget_Lambda([](TSharedPtr<FString> S){return SNew(STextBlock).Text(FText::FromString(*S));})
  .OnSelectionChanged_Lambda([](TSharedPtr<FString> S,ESelectInfo::Type){int32 I=Options.IndexOfByKey(S);if(I!=INDEX_NONE)ChangeSelection(I);})
  [SNew(STextBlock).Text_Lambda([]{return FText::FromString(*Options[Selection]);})]]
 +SVerticalBox::Slot().AutoHeight().Padding(16,4)[SNew(SHorizontalBox)
  +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(SSlider).Value_Lambda([]{return Pending;}).OnValueChanged_Lambda([](float V){ChangeWeight(V);})]
  +SHorizontalBox::Slot().AutoWidth().Padding(12,0)[SNew(SBox).WidthOverride(85)[SNew(SNumericEntryBox<float>).MinValue(0.f).MaxValue(1.f).MinSliderValue(0.f).MaxSliderValue(1.f).Value_Lambda([]{return TOptional<float>(Pending);}).OnValueChanged_Lambda([](float V){ChangeWeight(V);})]]]
 +SVerticalBox::Slot().AutoHeight().Padding(16,8)[SNew(SCheckBox).IsChecked_Lambda([]{return LiveMode?ECheckBoxState::Checked:ECheckBoxState::Unchecked;}).OnCheckStateChanged_Lambda([](ECheckBoxState V){SetLiveMode(V==ECheckBoxState::Checked);})[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(TEXT("Live Mode：拖動權重／切換係數即時套用")))]]
 +SVerticalBox::Slot().AutoHeight().Padding(16,8)[SNew(SCheckBox).IsChecked_Lambda([]{return Mixed?ECheckBoxState::Checked:ECheckBoxState::Unchecked;}).OnCheckStateChanged_Lambda([](ECheckBoxState S){Mixed=S==ECheckBoxState::Checked;})[SNew(STextBlock).Text(FText::FromString(TEXT("混合模式：套用時保留其他係數（預設關閉）")))]]
 +SVerticalBox::Slot().AutoHeight().Padding(16,4)[SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(8,4))
  +SWrapBox::Slot()[SNew(SButton).Text(FText::FromString(TEXT("◀ 上一項並套用"))).OnClicked_Lambda([]{Step(-1);return FReply::Handled();})]
  +SWrapBox::Slot()[SNew(SButton).Text(FText::FromString(TEXT("套用／切換"))).OnClicked_Lambda([]{Apply(Selection,Pending,Mixed);return FReply::Handled();})]
  +SWrapBox::Slot()[SNew(SButton).Text(FText::FromString(TEXT("下一項並套用 ▶"))).OnClicked_Lambda([]{Step(1);return FReply::Handled();})]]
 +SVerticalBox::Slot().AutoHeight().Padding(16,8)[SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(8,4))
  +SWrapBox::Slot()[SNew(SButton).Text(FText::FromString(TEXT("全部清零（中性）"))).OnClicked_Lambda([]{if(Start()){Source->Values.Init(0.f,52);Source->Push();Applied=TEXT("全部 52 項 = 0（中性）");}return FReply::Handled();})]
  +SWrapBox::Slot()[SNew(SButton).Text(FText::FromString(TEXT("停止測試／恢復 Live Link"))).OnClicked_Lambda([]{Restore();return FReply::Handled();})]]
 +SVerticalBox::Slot().AutoHeight().Padding(16,4)[SNew(STextBlock).AutoWrapText(true).Text_Lambda([]{return FText::FromString(Applied);})]
 +SVerticalBox::Slot().AutoHeight().Padding(16,4)[SNew(STextBlock).AutoWrapText(true).Text_Lambda([]{return FText::FromString(Status);})]
 +SVerticalBox::Slot().FillHeight(1).Padding(16,8)[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(TEXT("僅支援具有匹配 Subject 的 Live Link Pose 動畫節點。移除／取消勾選會立即恢復該角色。關閉視窗會全部恢復；不改角色資產。追蹤網格仍是相機資料。")))]]);
 if(!TickHandle.IsValid())TickHandle=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Tick));
 return W;
}
static void EnsureTabSpawner(){if(!FGlobalTabmanager::Get()->HasTabSpawner(TabId))FGlobalTabmanager::Get()->RegisterNomadTabSpawner(TabId,FOnSpawnTab::CreateStatic(&SpawnTab)).SetDisplayName(FText::FromString(TEXT("FaceCap ARKit 52 表情檢視"))).SetMenuType(ETabSpawnerMenuType::Hidden);}
static void Open(){if(!FSlateApplication::IsInitialized())return;EnsureTabSpawner();FGlobalTabmanager::Get()->TryInvokeTab(TabId);}

}

class FFaceCapBlendshapeInspectorModule : public IModuleInterface {
 TUniquePtr<FAutoConsoleCommand> Command;
public:
 void StartupModule() override {FaceInspector::EnsureTabSpawner();
  Command=MakeUnique<FAutoConsoleCommand>(TEXT("FaceCap.BlendshapeInspector"),TEXT("Open ARKit 52 inspector"),FConsoleCommandDelegate::CreateStatic(&FaceInspector::Open));
  UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this,&FFaceCapBlendshapeInspectorModule::RegisterMenu));
 }
 void RegisterMenu(){FToolMenuOwnerScoped Owner(this);UToolMenu* M=UToolMenus::Get()->ExtendMenu(TEXT("LevelEditor.MainMenu.Tools"));M->FindOrAddSection(TEXT("FaceCap")).AddMenuEntry(TEXT("FaceCapBlendshapeInspector"),FText::FromString(TEXT("FaceCap ARKit 52 表情檢視")),FText::FromString(TEXT("逐項比較所有角色的 Blendshape")),FSlateIcon(),FUIAction(FExecuteAction::CreateStatic(&FaceInspector::Open)));}
 void ShutdownModule() override {FaceInspector::Restore();if(auto W=FaceInspector::DockTab.Pin())W->RequestCloseTab();FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(FaceInspector::TabId);if(FaceInspector::TickHandle.IsValid())FTSTicker::GetCoreTicker().RemoveTicker(FaceInspector::TickHandle);UToolMenus::UnRegisterStartupCallback(this);UToolMenus::UnregisterOwner(this);Command.Reset();}
};
IMPLEMENT_MODULE(FFaceCapBlendshapeInspectorModule,FaceCapBlendshapeInspector)
extern "C" __declspec(dllexport) int FaceInspectorOpen(){if(!IsInGameThread())return 1;static FFaceCapBlendshapeInspectorModule SessionMenu;static bool MenuRegistered=false;if(!MenuRegistered){SessionMenu.RegisterMenu();MenuRegistered=true;}FaceInspector::Open();return 0;}
extern "C" __declspec(dllexport) int FaceInspectorSet(int32 Index,float Value,bool Keep){if(!IsInGameThread())return 1;return FaceInspector::Apply(Index,Value,Keep)?0:2;}
extern "C" __declspec(dllexport) int FaceInspectorStop(){if(!IsInGameThread())return 1;FaceInspector::Restore();return 0;}
extern "C" __declspec(dllexport) int FaceInspectorReport(const wchar_t* Path){
 using namespace FaceInspector;if(!IsInGameThread())return 1;auto J=MakeShared<FJsonObject>();J->SetBoolField(TEXT("active"),Active);J->SetBoolField(TEXT("liveMode"),LiveMode);J->SetNumberField(TEXT("pendingWeight"),Pending);J->SetBoolField(TEXT("dockable"),true);J->SetStringField(TEXT("tabId"),TabId.ToString());J->SetBoolField(TEXT("windowOpen"),DockTab.IsValid());J->SetStringField(TEXT("subject"),Subject.ToString());J->SetStringField(TEXT("applied"),Applied);J->SetNumberField(TEXT("selection"),Selection);J->SetNumberField(TEXT("curveCount"),52);J->SetNumberField(TEXT("previewComponents"),Preview.Num());J->SetNumberField(TEXT("previousSubjects"),Previous.Num());J->SetNumberField(TEXT("routes"),Routes.Num());TArray<TSharedPtr<FJsonValue>> Targets;for(auto& E:Actors){auto R=MakeShared<FJsonObject>();R->SetStringField(TEXT("key"),E->Key);R->SetStringField(TEXT("label"),E->Label);R->SetBoolField(TEXT("included"),E->Included);Targets.Add(MakeShared<FJsonValueObject>(R));}J->SetArrayField(TEXT("actors"),Targets);TArray<TSharedPtr<FJsonValue>> Routing;for(auto& R:Routes)if(auto* A=R.Anim.Get()){auto V=MakeShared<FJsonObject>();V->SetStringField(TEXT("anim"),A->GetPathName());V->SetStringField(TEXT("original"),R.Original.Name.ToString());if(auto* N=Node(A,R.Property))V->SetStringField(TEXT("current"),N->LiveLinkSubjectName.Name.ToString());Routing.Add(MakeShared<FJsonValueObject>(V));}J->SetArrayField(TEXT("routing"),Routing);auto Values=MakeShared<FJsonObject>();
 if(auto* C=Client()){FLiveLinkSubjectFrameData Frame;if(C->EvaluateFrame_AnyThread(FLiveLinkSubjectName(Subject),ULiveLinkBasicRole::StaticClass(),Frame)){auto* S=Frame.StaticData.Cast<FLiveLinkBaseStaticData>();auto* D=Frame.FrameData.Cast<FLiveLinkBaseFrameData>();for(int32 I=0;I<S->PropertyNames.Num()&&I<D->PropertyValues.Num();I++)Values->SetNumberField(S->PropertyNames[I].ToString(),D->PropertyValues[I]);}}
 TArray<TSharedPtr<FJsonValue>> Subjects;if(auto* C=Client())for(const auto& K:C->GetSubjects(true,true)){auto R=MakeShared<FJsonObject>();R->SetStringField(TEXT("name"),K.SubjectName.Name.ToString());R->SetStringField(TEXT("source"),K.Source.ToString());R->SetBoolField(TEXT("enabled"),C->IsSubjectEnabled(K,false));Subjects.Add(MakeShared<FJsonValueObject>(R));}J->SetArrayField(TEXT("subjects"),Subjects);J->SetObjectField(TEXT("evaluated"),Values);FString Text;auto W=TJsonWriterFactory<>::Create(&Text);FJsonSerializer::Serialize(J,W);return FFileHelper::SaveStringToFile(Text,Path)?0:2;
}


extern "C" __declspec(dllexport) int FaceInspectorActor(const wchar_t* Name,bool Include){using namespace FaceInspector;if(!IsInGameThread())return 1;FString S(Name);bool Found=false;if(auto* W=CurrentWorld())for(TActorIterator<AActor> I(W);I;++I)if(I->GetName()==S||I->GetPathName()==S){Found=true;if(Include)AddActor(*I);else {const FString K=ActorKey(*I);Actors.RemoveAll([&](const auto& E){return E->Key==K;});}}if(ActorList)ActorList->RequestListRefresh();if(Active)RefreshPreview();return Found?0:2;}
extern "C" __declspec(dllexport) int FaceInspectorDiscover(){if(!IsInGameThread())return 1;FaceInspector::Discover();return 0;}


extern "C" __declspec(dllexport) int FaceInspectorLive(bool Enabled){if(!IsInGameThread())return 1;FaceInspector::SetLiveMode(Enabled);return 0;}
extern "C" __declspec(dllexport) int FaceInspectorWeight(float Value){if(!IsInGameThread()||!FMath::IsFinite(Value)||Value<0||Value>1)return 1;FaceInspector::ChangeWeight(Value);return 0;}
extern "C" __declspec(dllexport) int FaceInspectorSelect(int32 Index){if(!IsInGameThread()||Index<0||Index>=52)return 1;FaceInspector::ChangeSelection(Index);if(FaceInspector::Combo)FaceInspector::Combo->SetSelectedItem(FaceInspector::Options[Index]);return 0;}
extern "C" __declspec(dllexport) int FaceInspectorClose(){if(!IsInGameThread())return 1;if(auto T=FaceInspector::DockTab.Pin())T->RequestCloseTab();return 0;}
extern "C" __declspec(dllexport) int FaceInspectorCloseLegacyWindow(){if(!IsInGameThread())return 1;auto Windows=FSlateApplication::Get().GetTopLevelWindows();for(auto W:Windows)if(W->GetTitle().ToString()==TEXT("FaceCap — ARKit 52 表情檢視"))W->RequestDestroyWindow();return 0;}
