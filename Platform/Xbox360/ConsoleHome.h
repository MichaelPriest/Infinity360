#pragma once
#include "GameScanner.h"
#include "MenuNavigation.h"
#include "PadReport.h"
#include "HomeCanvas.h"
#include "ThemeCatalog.h"
#include "CloudTv.h"
#include "TvRemoteProtocol.h"
#include "Modules/Emulators/Ps1CoverIndex.h"
#include "CollectionStore.h"
#include "ContentCatalog.h"
#include "FileWorkspace.h"
#include "StorageInfo.h"
#include "TransferRate.h"
#include "NetworkInfo.h"
#include "InternetProbe.h"
#include "LanPeerProbe.h"
#include "LanPeerConfig.h"
#include "SmbProbe.h"
#if defined(__XSDK__) && defined(INFINITY_EXPERIMENTAL_SMB_MENU)
#include "SmbReadSession.h"
#include "SmbConsoleStage.h"
#endif
#include "TrainerCatalog.h"
#include "StoreCatalog.h"
#include "StoreDownloadHistory.h"
#include "UnityCatalog.h"
#include "ContentBackup.h"
#include "ContentInstall.h"
#include "PackageImport.h"
#include "DiscSet.h"
#include "DiscInstaller.h"
#include "DashboardUpdate.h"
#include "ConsoleStatus.h"
#include "ClockWeather.h"
#include "LaunchStatistics.h"
#include "GpdAchievements.h"
#include "NotificationCenter.h"
#include "QuickGuide.h"
#include "SocialProfile.h"
#include "ProfilePrivileges.h"
#include "AvatarPreview.h"
#include "AvatarLocal3D.h"
#include "AvatarManifest.h"
#include "FriendRoster.h"
#include "SystemTelemetry.h"
#include "VideoTelemetry.h"
#include "DisplaySafeArea.h"
#include "IdleScreen.h"
#include "ResidentPlugins.h"
#include "ThermalTelemetry.h"
#include "ConsolePower.h"
#include "PluginRegistry.h"
#include "FtpServer.h"
#include <map>
#include <utility>
#include <set>

#include "Modules/Scripts/LuaRepository.h"
namespace InfinityLua { struct Library; struct SubtitleResult; }

class ConsoleHome {
public:
    enum Key { Left=MenuLeft, Right=MenuRight, Up=MenuUp, Down=MenuDown, Accept=MenuAccept, Back=MenuBack,
               Favorite=MenuFavorite, Refresh=MenuRefresh, PageUp=MenuPageUp, PageDown=MenuPageDown, Guide=MenuGuide, Search=MenuSearch, TvGroups=MenuGroups, TvClearHistory=MenuClearHistory, TvSettings=MenuSettings, GlobalGuide=100, Context=101, TestInternet=102 };
    ConsoleHome(const std::string& dataDir, const std::vector<std::string>& gameRoots, unsigned initialLayout=1);
    void Load();
    bool RemoteAllowed(Key key)const;
    std::string RemoteSnapshot(bool playback=false)const;
    std::string RemoteCatalog(const TvRemote::Request& request)const;
    void LoadRemoteStore(){store_.Load();RebuildStore();if(storeDownloads_)RebuildStoreDownloads();}
    bool RemoteStoreAction(const TvRemote::Request& request);
    bool RemoteStoreEnabled()const;
    static bool RemoteKey(TvRemote::Key command,Key& key);
    unsigned SafeArea()const{return safeArea_;}
    unsigned IdleMinutes()const{return idleMinutes_;}
    unsigned Language()const{return language_;}
    bool AnimationsEnabled()const{return (appearanceEditor_?appearanceDraft_:appearance_).animations!=0;}
    struct PadSample {
        int slot=-1;
        unsigned buttons=0,direction=0;
        int lx=0,ly=0,rx=0,ry=0,lt=0,rt=0;
    };
    bool TestingPad()const{return testingPad_;}
    bool ObservePad(const PadSample& input,uint64_t now=TransferRate::Now());
    uint64_t VisualScene()const;
    bool SettingsActive()const{return appearanceEditor_;}
    const NavigationSettings& Navigation()const{return appearanceEditor_?navigationDraft_:navigation_;}
    bool CategoryFocused()const{
        return appearanceEditor_?(resourcesOpen_?resourceRail_:settingsRail_):(GridListing()&&gridFilter_);
    }
    size_t FeaturedKey()const{return ApprovedHeader()?approvedHero_:0;}
    std::string ClockLabel(int64_t epoch)const{return ClockWeather::Time(epoch,clockSettings_.offset);}
    bool TakeWeatherRequest(unsigned& city){if(internet_.Running()||!weatherPending_)return false;weatherPending_=false;city=clockSettings_.city;return city!=0;}
    bool WeatherAutoDue(int64_t now);
    bool ApprovedHeader()const{return page_==Home&&layout_==1&&!storeActive_&&!homeEditing_&&!importPreview_;}
    void WeatherResult(const ClockWeather::Reading& reading,const std::string& message){if(reading.valid&&reading.city==clockSettings_.city)weather_=reading;lastWeatherAttempt_=std::time(nullptr);notice_=message;}
    size_t UnreadNotifications()const{return notifications_.UnreadCount();}
    bool QuickGuideOpen()const{return quickGuideOpen_;}
    bool ContextOpen()const{return contextOpen_;}
    // Read-only playback overlay: no native social or module requests are queued.
    void DrawPlaybackGuide(HomeCanvas& c,int row)const;
    // Console provider or explicitly marked host test fixture.
    void SetSocialSnapshot(const InfinitySocial::Snapshot& snapshot,int preferred=-1){
        const auto previous=social_;
        social_=InfinitySocial::Resolve(snapshot,preferred);friendRoster_.Observe(social_);avatarPreview_.Observe(social_);privileges_.Observe(social_);
        avatarRefresh_.Observe(social_);nativeSocialQueue_.Observe(social_);if(!InfinitySocial::SameArtAccount(previous,social_)){avatarManifest_={};avatarBudget_={};avatarExitConfirm_.Cancel();avatarBodyPending_=false;privilegePending_=false;friendRosterPending_=false;}
        if(!friendRoster_.KnownFor(social_)){friendFreshness_.Clear();friendRow_=0;}
    }
    const InfinitySocial::Header& SocialHeader()const{return social_;}
    bool SocialGuideFocused()const{return quickGuideOpen_&&!quickGuideEditing_&&socialGuideFocus_;}
    bool FriendGuideOpen()const{return quickGuideOpen_&&friendGuideOpen_;}
    bool AvatarGuideOpen()const{return quickGuideOpen_&&avatarGuideOpen_;}
    bool TakeAvatarBodyRequest(){const bool pending=avatarBodyPending_;avatarBodyPending_=false;return pending&&AvatarGuideOpen();}
    bool AvatarAutoDue(std::uint64_t now)const{return avatarRefresh_.Due(social_,now);}
    void AvatarBodyResult(const InfinitySocial::AvatarPreview& preview,const std::string& message,
                          std::uint64_t now=0,bool manual=true){
        avatarPreview_=preview;avatarPreview_.Observe(social_);avatarRefresh_.Mark(social_,now);
        if(manual)notice_=message;
    }
    void AvatarManifestResult(const InfinitySocial::Header& before,const InfinitySocial::AvatarManifestSummary& result){
        avatarManifest_=InfinitySocial::SameArtAccount(before,social_)?result:InfinitySocial::AvatarManifestSummary{};
    }
    bool CommunicationGuideOpen()const{return quickGuideOpen_&&communicationGuideOpen_;}
    bool PrivilegeGuideOpen()const{return CommunicationGuideOpen()&&privilegeGuideOpen_;}
    bool TakePrivilegeRequest(){const bool requested=privilegePending_;privilegePending_=false;return requested&&PrivilegeGuideOpen();}
    void PrivilegeResult(const InfinitySocial::ProfilePrivileges& result,const std::string& message){
        privileges_=result;privileges_.Observe(social_);notice_=message;
    }
    bool ExpirePrivileges(std::uint64_t now){return privileges_.Expire(social_,now);}
    void AvatarBudgetResult(const InfinitySocial::Header& before,const InfinitySocial::AvatarAssetBudget& budget){
        avatarBudget_=InfinitySocial::SameArtAccount(before,social_)?budget:InfinitySocial::AvatarAssetBudget{};
    }
    void SetAvatarCapabilities(const InfinitySocial::AvatarCapabilities& caps){avatarCapabilities_=caps;}
    bool SetAvatarFrame(const InfinitySocial::Header& before,unsigned w,unsigned h,const std::vector<unsigned char>& rgba){
        return avatarPreview_.Set(before,social_,w,h,rgba);
    }
    bool TakeFriendRosterRequest(){const bool pending=friendRosterPending_;friendRosterPending_=false;return pending&&FriendGuideOpen();}
    void FriendRosterResult(const InfinitySocial::FriendRoster& roster,const std::string& message,std::uint64_t now=0);
    bool UpdateFriendPresence(std::uint64_t now,bool autoEnabled,bool allowed);
    bool HasFriendPresence()const{return friendRoster_.KnownFor(social_);}
    std::size_t FriendsPlaying(std::uint32_t title)const{return HasFriendPresence()?InfinitySocial::FriendsPlayingTitle(friendRoster_.Rows(),title):0;}
    InfinitySocial::NativeAction TakeNativeSocialRequest(unsigned* title=nullptr,std::uint64_t* target=nullptr){
        const auto request=nativeSocialQueue_.Take(social_);
        if(title)*title=0;
        if(target)*target=0;
        if(InfinitySocial::TargetedSocialAction(request.action)){
            if(!target||!FriendGuideOpen()||!friendFreshness_.Fresh(TransferRate::Now())||
               !friendRoster_.ContainsTarget(social_,request.target,request.action))
                return InfinitySocial::NativeAction::None;
            *target=request.target;
        }
        if(title)*title=request.title;
        return request.action;
    }
    void NativeSocialResult(const std::string& message){socialPolled_=false;socialArtPolled_=false;privileges_.Clear();avatarPreview_.Clear();avatarRefresh_.Clear();avatarManifest_={};avatarBudget_={};notice_=message;}
    void NativeSocialSignal(const char* message){if(message)RecordEvent(message);}
    bool TakeSigninRequest(){const bool pending=signinPending_;signinPending_=false;return pending;}
    void SigninResult(bool accepted){nativeSocialQueue_.Clear();socialPolled_=false;socialArtPolled_=false;privileges_.Clear();avatarPreview_.Clear();avatarRefresh_.Clear();avatarManifest_={};avatarBudget_={};notice_=accepted?"Selecao de perfil solicitada ao Xbox.":"O Xbox nao abriu a selecao de perfil.";}
    const std::string& QuickGuideOrder()const{return quickGuideOrder_;}
    bool IdleEligible()const{return page_==Home&&approvedGroup_<0&&!weatherPanel_&&!quickGuideOpen_&&!contextOpen_&&!homeEditing_&&!importPreview_&&!storeActive_&&!searchActive_&&!TransferRunning()&&!ftp_.Running()&&!peerProbe_.Running();}
    void ControllerChanged();
    std::string Press(Key key);  // Only confirmation on an installed title supplies a launch path.
    void Draw(HomeCanvas& canvas, const std::string& clock, int64_t now=-1) const;
    std::string TakeMovie();
    void RecordTvPlayed(){tv_.RecordPlayed();}
    TvPlaybackInfo PlayingTvInfo(int64_t now)const{return tv_.PlayingInfo(now);}
    void ToggleTvPlayingFavorite(){tv_.TogglePlayingFavorite();}
    void FinishTvPlayback(){tv_.FinishPlayback();}
    bool CanZapTv()const{return tv_.CanZap();}
    std::vector<TvChannelChoice> TvChannelChoices(const std::function<bool(const std::string&)>& supported={})const{return tv_.ChannelChoices(supported);}
    std::string ChooseRemoteTvChannel(const std::string& id,const std::function<bool(const std::string&)>& supported){return page_!=Home&&section_==Iptv&&!TransferRunning()?tv_.ChooseRemoteChannel(id,supported):std::string{};}
    std::string ChooseTvChannel(size_t row,const std::function<bool(const std::string&)>& supported={}){return TransferRunning()?std::string{}:tv_.ChooseChannel(row,supported);}
    std::vector<unsigned char> PlayingTvLogo()const{return tv_.PlayingLogo();}
    std::string ZapTv(int direction,const std::function<bool(const std::string&)>& supported={}){return TransferRunning()?std::string{}:tv_.Zap(direction,supported);}
    bool Tick();
    void StopFtp() {ftp_.Stop();}
    bool AvatarLaunchBusy()const{return TransferRunning()||ftp_.Running()||peerProbe_.Running();}
    bool TakeNativeStoreRequest(StoreItem& item);
    bool TakeProviderRequest(StoreProvider& provider);
    bool TakeLuaDownload(InfinityLuaRepo::Entry& entry);
    bool TakeLuaManifest(InfinityLuaRepo::Manifest& manifest);
    void LuaManifestResult(const std::string& message,bool success);
    void LuaDownloadResult(const std::string& message,bool success);
    bool TakeUnityRequest(XboxExecutionInfo& info);
    bool TakeArtRequest(unsigned& title,bool& cover,bool& remote);
    bool TakeCoverBatch(std::vector<unsigned>& titles);
    bool TakeDashboardUpdate(StoreItem& item);
    bool TakeDashboardReleaseCheck();
    bool TakeDashboardDownload(StoreItem& item);
    void DashboardReleaseResult(const StoreItem& item,const std::string& message,bool success);
    void DashboardDownloadResult(const std::string& message,bool success);
    bool TakeDashboardLaunch(StoreItem& item);
    void DashboardLaunchResult(const std::string& message);
    void DashboardUpdateResult(const std::string& message,bool success);
    void CoverBatchResult(unsigned saved,unsigned failed,bool cancelled);
    void ArtResult(const std::string& message,bool success);
    bool TakeBackupRequest(XboxContentPackage& selected);
    bool TakeContentInstall(ContentInstall::Request& item,XboxExecutionInfo& game);
    void ContentInstallResult(const std::string& message,bool success);
    bool TakeRecoverRequest(ContentBackup::Record& selected,bool& verifyOnly);
    void RecoverResult(const std::string& message,bool success);
    void BackupResult(const std::string& message,bool success);
    bool TakeUnityDownload(XboxExecutionInfo& info,UnityUpdate& update);
    void UnityDownloadResult(const std::string& message,bool success);
    void UnityResult(const std::vector<UnityUpdate>& updates,const std::string& message,bool success);
    void ProviderResult(const std::string& message,bool success);
    bool TakeStoreInstallRequest(StoreItem& item);
    bool TakeDiscInstallRequest(DiscInstallRequest& request);
    bool TakePackageImport(PackageLaunch::Ticket& ticket);
    void PackageImportResult(const std::string& message,bool success);
    bool TakeDiscSystemExit();
    void DiscInstallResult(const std::string& message,bool success);
    void StoreInstallResult(const std::string& message,bool success);
    struct DownloadView {unsigned tab=0;size_t row=0;std::vector<size_t> library;std::string notice;};
    void BrowseDownload(DownloadView& view,Key key);
    void ManageActiveDownload(DownloadView& view,Key key,const StoreItem& active);
    void DrawDownload(HomeCanvas&,const DownloadView&,const StoreItem&,unsigned long long,unsigned long long,const std::string&)const;
    void NativeStoreResult(const std::string& message,bool success);
    bool TransferRunning() const { return transfer_.Status()==FileTransfer::Running || !copyQueue_.empty(); }
    void PlayerMessage(const std::string& text) { tv_.PlayerMessage(text); }
    void LaunchFailed();
    void RecordLaunchAttempt(const std::string& path);
    void RecordLaunchFailure(const std::string& path);
    LaunchStatistics::Entry LaunchStats(const std::string& path)const{return launchStats_.Get(path);}
private:
    enum Section { Library, Iptv, Apps, Emulators, Files, System, Recent, Favorites };
    enum Page { Home, Listing, Details };
    std::string dir_, notice_;
    LaunchStatistics launchStats_;
    bool quickGuideOpen_=false,quickGuideEditing_=false;
    bool quickGuideOverlayOnly_=false;
    std::string quickGuideReturnNotice_;
    void ToggleGlobalGuide();
    void CloseQuickGuide();
    int quickGuideRow_=0;
    bool socialGuideFocus_=false;
    int socialGuideRow_=0;
    bool friendGuideOpen_=false,friendRosterPending_=false;
    bool avatarGuideOpen_=false,avatarBodyPending_=false;
    InfinityAvatar3D::Style localAvatar_,localAvatarDraft_;
    mutable std::vector<unsigned char> localAvatarPixels_;
    bool localAvatarEditing_=false;
    unsigned localAvatarField_=0,localAvatarFrame_=0;
    int localAvatarRotation_=0;
    std::uint64_t localAvatarAt_=0;
    bool DrawLocalAvatar(HomeCanvas&,int,int,int,int)const;
    InfinitySocial::ProfileArt profileArt_=InfinitySocial::ProfileArt::Avatar;
    bool communicationGuideOpen_=false;
    bool privilegeGuideOpen_=false,privilegePending_=false;
    InfinitySocial::ProfilePrivileges privileges_;
    void DrawPrivilegeGuide(HomeCanvas& c)const;
    int communicationRow_=0;
    void DrawCommunicationGuide(HomeCanvas& c)const;
    void PressCommunicationGuide(Key key);
    InfinitySocial::AvatarCapabilities avatarCapabilities_;
    InfinitySocial::AvatarPreview avatarPreview_;
    InfinitySocial::AvatarRefresh avatarRefresh_;
    InfinitySocial::AvatarManifestSummary avatarManifest_;
    InfinitySocial::AvatarAssetBudget avatarBudget_;
    void DrawAvatarGuide(HomeCanvas& c)const;
    std::size_t friendRow_=0;
    InfinitySocial::FriendFilter friendFilter_=InfinitySocial::FriendFilter::All;
    InfinitySocial::FriendRoster friendRoster_;
    InfinitySocial::FriendFreshness friendFreshness_;
    bool friendAutoEnabled_=false;
    void DrawFriendGuide(HomeCanvas& c)const;
    void PressFriendGuide(Key key);
    InfinitySocial::AvatarExitConfirmation avatarExitConfirm_;
    InfinitySocial::NativeRequestQueue nativeSocialQueue_;
    void OpenProfileGuide();
    int quickGuideEditStartRow_=0;
    std::string quickGuideOrder_=QuickGuide::Default(),quickGuideDraft_;
    void OpenQuickGuideAction(unsigned action);
    void DrawQuickGuide(HomeCanvas& c,int playbackRow=-1)const;
    struct ContextAction { const char* label; Key key; };
    std::vector<ContextAction> ContextActions()const;
    void DrawContext(HomeCanvas& c)const;
    bool contextOpen_=false;
    size_t contextRow_=0;
    std::vector<ContextAction> contextActions_;
    void DrawSocialHeader(HomeCanvas& c,int x,int y,int w)const;
    void DrawSocialGuide(HomeCanvas& c,bool playback=false)const;
    InfinitySocial::Header social_;
    InfinitySocial::SessionEvents socialEvents_;
    InfinitySocial::CounterEvents socialCounters_;
    uint64_t lastSocialPoll_=0;
    uint64_t lastSocialArtPoll_=0;
    bool socialArtPolled_=false;
    bool socialPolled_=false,signinPending_=false;
    std::vector<std::string> roots_, baseRoots_, history_, favorites_, pinned_, hidden_, launched_, folders_;
    std::vector<Game> games_, tools_;
    InfinityPs1::Index ps1Covers_;
    std::set<unsigned> translationReferences_;
    std::vector<int> toolKinds_; // 1 = installed, 2 = plugin, 3 = homebrew
    std::vector<const Game*> visible_;
    std::vector<FolderEntry> files_;
    CloudTv tv_;
    CollectionStore collections_;
    FileWorkspace fileWorkspace_;
    FtpServer ftp_;
    void ToggleFtp(bool allowUpload=false);
    std::string FtpRootId()const;
    void CycleFtpRoot();
    FileTransfer transfer_;
    TransferRate copyRate_;
    std::vector<WorkspaceCopyStep> copyQueue_;
    std::string activeCopyTarget_;
    bool StartNextCopy();
    bool copyPaused_;
    bool EnqueueCopy();
    void MovePin(int direction);
    void DrawTransfers(HomeCanvas& c) const;
    bool storeDownloads_;
    int storeDownloadRow_;
    unsigned storeDownloadFilter_=0;
    std::vector<size_t> downloadHistoryRows_;
    void DrawStoreDownloads(HomeCanvas& c) const;
    void RebuildStoreDownloads();
    StoreDownloads downloadList_;
    void RecordEvent(const std::string& message);
    void LoadEvents();
    NotificationCenter notifications_;
    NotificationCenter::Filter eventFilter_=NotificationCenter::All;
    int eventRow_=0;
    void MarkNotifications(bool all);
    void DrawEvents(HomeCanvas& c) const;
    std::vector<StorageVolume> storageVolumes_;
    size_t storagePage_;
    void RefreshStorage();
    void DrawStorage(HomeCanvas& c) const;
    void DrawDiscInstall(HomeCanvas& c) const;
    bool packageImportPending_=false;
    PackageLaunch::Ticket packageImportTicket_{};
    enum DiscMethod { ExtractDvd, ConvertGod, ImportPackage, OpenSystem, DiscMethodCount };
    int discDestination_=0,discMode_=ExtractDvd;
    DiscInstallRequest pendingDisc_;
    bool discConfirm_=false,discPending_=false,discSystemExit_=false,discKnown_=false;
    XboxExecutionInfo discIdentity_{};
    StorageVolume discVolume_{};
    void RefreshDiscInstall();
    bool PollHomeDisc(bool force=false);
    void OpenHomeDiscInstall(bool god);
    void DrawHomeDisc(HomeCanvas& c,int x,int y,int w,int h,bool focused)const;
    bool homeDiscKnown_=false,homeDiscPolled_=false;
    uint64_t homeDiscAt_=0;
    XboxExecutionInfo homeDiscIdentity_{};
    std::string homeDiscName_,homeDiscCover_;
    bool settingsReturnSystem_=false,settingsChild_=false;
    void ReturnToSettings();
    NetworkSnapshot network_;
    InfinityHttps::Status httpsStatus_;
    InfinityHttps::InternetProbe internet_;
    LanPeerProbe peerProbe_;
    bool networkPeer_=false,peerEditing_=false,peerOptions_=false;
    unsigned peerMode_=0,peerDuration_=0;
    unsigned peerOctet_=0;
    LanPeerConfig::Octets peerDraft_{{192,168,1,2}};
    void RefreshNetwork();
    SmbProbe smbProbe_;
    bool smbPage_=false,smbEditing_=false;
    unsigned smbOctet_=0;
    LanPeerConfig::Octets smbDraft_{{192,168,1,2}};
    void DrawSmb(HomeCanvas& c)const;
#if defined(__XSDK__) && defined(INFINITY_EXPERIMENTAL_SMB_MENU)
    enum SmbUi { SmbClosed,SmbCredentials,SmbConnecting,SmbBrowsing,SmbDestination,SmbCopying,SmbError };
    SmbUi smbUi_=SmbClosed;
    SmbConsoleStage smbStage_;
    SmbReadSession smbSession_;
    SmbBrowser smbBrowser_;
    SmbBrowser::CopyPlan smbPlan_;
    std::string smbCredentials_[4];
    unsigned smbField_=0,smbChar_=0,smbDest_=0;
    bool smbConfirm_=false;
    std::vector<std::string> smbDestinations_;
    std::string smbMessage_;
    void CloseSmbSession();
    void PressSmbSession(Key key);
    bool TickSmbSession();
    void DrawSmbSession(HomeCanvas& c)const;
    bool SmbEnabled(bool writes=false)const;
    void WipeSmbCredentials();
#endif
    SystemTelemetry telemetry_;
    VideoTelemetry videoTelemetry_;
    bool telemetryVideo_=false,thermalPage_=false;
    ThermalTelemetry thermal_,headerThermal_;
    uint64_t headerThermalAt_=0;
    bool headerThermalSampled_=false,automaticSensors_=false;
    ThermalHistory thermalHistory_;
    bool coolingPage_=false;
    unsigned thermalLimit_=0;
    void DrawCooling(HomeCanvas& c)const;
    void DrawThermal(HomeCanvas& c)const;
    void DrawTelemetry(HomeCanvas& c) const;
    void RefreshResidentPlugins();
    void DrawResidentPlugins(HomeCanvas& c) const;
    std::vector<ResidentConfig> residentConfigs_;
    size_t residentSource_=0;
    bool localPlugins_=false;
    int localPluginRow_=0;
    std::vector<PluginDescriptor> localPluginItems_;
    std::set<std::string> disabledPluginIds_;
    void RefreshLocalPlugins();
    void DrawLocalPlugins(HomeCanvas& c)const;
    bool PluginAllowed(const PluginDescriptor& item)const;
    void ToggleLocalPlugin();
    void DrawNetwork(HomeCanvas& c) const;
    size_t fileRoot_;
    bool pasteConfirm_, scanPathConfirm_, fileAction_, deleteConfirm_, cutMode_;
    int fileActionRow_;
    bool multiSelect_;
    std::vector<std::string> copyNames_;
    std::string actionDir_, actionName_;
    void DrawFileActions(HomeCanvas& c) const;
    void ToggleScanPath(bool packages=false);
    void LoadScanPaths();
    std::vector<std::string> configuredRoots_,disabledRoots_,luaScripts_;
    bool libraryPathsPage_=false,luaPage_=false,packagePathsPage_=false;
    std::vector<std::string> packageRoots_,configuredPackageRoots_,disabledPackageRoots_;
    int libraryPathRow_=0,luaRow_=0;
    bool libraryPicker_=false,libraryRemoveConfirm_=false,libraryRescanNeeded_=false;
    int libraryDevice_=0,libraryPickerRow_=0;
    std::vector<std::string> libraryPickerStack_,libraryPickerFolders_;
    std::vector<bool> libraryRootAvailable_;
    std::vector<std::string> libraryUiRoots_;
    void RefreshLibraryPathStatus();
    void OpenLibraryPaths();
    void RefreshLibraryPicker();
    void PressLibraryPaths(Key key);
    void SaveLibraryPath(const std::string& path,bool remove);
    void DrawLibraryPicker(HomeCanvas& c)const;
    void DrawLibraryPaths(HomeCanvas& c)const;
    void DrawLuaScripts(HomeCanvas& c)const;
    void RefreshLuaScripts();
    void PressLuaScripts(Key key);
    bool luaRepoPage_=false,luaRepoConfirm_=false,luaRepoRemove_=false,luaRepoRestore_=false;
    int luaRepoRow_=0,luaRepositoryIndex_=0;
    std::vector<InfinityLuaRepo::Repository> luaRepositories_;
    bool luaDownloadPending_=false,luaManifestPending_=false,luaManifestConfirm_=false;
    InfinityLuaRepo::Manifest luaManifest_;
    InfinityLuaRepo::Entry luaDownloadEntry_;
    std::vector<std::string> luaRepoStatuses_;
    void RefreshLuaRepositoryStatuses();
    std::vector<InfinityLuaRepo::Entry> luaRepoEntries_;
    void RefreshLuaRepository();
    void PressLuaRepository(Key key);
    void DrawLuaRepository(HomeCanvas& c)const;
    std::string LuaDirectory()const;
    InfinityLua::Library LuaLibrary()const;
    InfinityLua::SubtitleResult FormatLuaPage(const std::string& code,int first,int rows)const;
    bool RefreshLuaSubtitlePage();
    const std::string* LuaSubtitleAt(int row)const;
    enum LuaCategory { LuaUtilities, LuaFilters, LuaSorts, LuaSubtitles, LuaCategoryCount };
    unsigned luaCategory_=LuaUtilities;
    bool luaSortDescending_=false;
    std::string luaActiveSubtitle_,luaSubtitleCode_;
    std::vector<std::string> luaSubtitleLines_;
    int luaSubtitleFirst_=-1;
    std::string luaActiveSort_;
    std::map<std::string,size_t> luaSortRanks_;
    std::string luaActiveFilter_;
    std::set<std::string> luaFilterPaths_;
    void ToggleLibraryRoot();
    std::vector<GameScanner::Depth> scanDepths_;
    void ChangeLibraryDepth(int delta);
    std::string copyDir_, copyName_, renameName_;
    void StartFileEdit(bool rename);
    void ConfirmFileEdit();
    int focus_, row_, subtab_, systemTab_, gameSort_, searchCursor_;
    std::string homeOrder_, homeDraft_;
    int homeEditSlot_;
    bool homeEditing_;
    void DrawHomeEditor(HomeCanvas& c) const;
    bool storeActive_, storeDetails_, storeConfirm_;
    int storeTab_, storeRow_;
    StoreCatalog store_;
    std::vector<size_t> storeVisible_;
    void RebuildStore();
    bool TranslationMatches(const StoreItem& item) const;
    bool storeTranslationMatch_;
    bool nativeStorePending_;
    bool storeInstallPending_=false;
    bool storeProviders_=false,providerPending_=false;
    int providerRow_=0;
    std::string providerTicket_;
    size_t providerReviewRow_=0;
    std::vector<StoreProvider> providerReview_;
    StoreProvider providerDetach_;
    bool providerDetachPending_=false;
    std::string storeSource_="*";
    unsigned storeFilter_=0;
    bool storeSearchOpen_=false;
    int storeSearchCursor_=0;
    std::string storeSearchTerm_,storeSearchDraft_;
    void DrawStoreSearch(HomeCanvas& c)const;
    std::string StoreSourceLabel()const;
    StoreProvider providerRequest_;
    void DrawProviders(HomeCanvas& c) const;
    bool storeManage_=false,storeManageConfirm_=false;
    int storeManageRow_=0;
    void DrawStoreManage(HomeCanvas& c,const StoreItem& item) const;
    StoreItem storeInstallItem_;
    bool nativeBatch_=false;
    bool StartNativeStore(const StoreItem& item);
    bool NextNativeStore();
    StoreItem nativeStoreItem_;
    std::vector<StoreDownloadHistory::Entry> remoteStoreHistory_;
    bool downloadHistoryValid_=true;
    void DrawStore(HomeCanvas& c) const;
    bool importPreview_;
    std::vector<std::string> importFavorites_, importHistory_;
    void PreviewAuroraProfile();
    void ApplyAuroraProfile();
    void DrawAuroraProfile(HomeCanvas& c) const;
    int collectionIndex_, collectionRow_, keyboardMode_; // 0 search, 1 create, 2 rename
    bool searchActive_, collectionPicker_, deleteCollectionConfirm_;
    std::string searchTerm_, searchDraft_, pickerGame_;
    void ApplySearch();
    bool contentActive_, contentKnown_;
    bool backupConfirm_=false,backupPending_=false,recoverConfirm_=false,recoverPending_=false,archiveTuConfirm_=false;
    ContentBackup::Record recoverItem_;
    bool verifyOnly_=false;
    bool contentInstallActive_=false,contentInstallConfirm_=false,contentInstallPending_=false,contentInstallKnown_=false;
    ContentInstall::Request contentInstallItem_{};
    std::string contentInstallStaged_,contentInstallBackup_;
    void RefreshContentInstall();
    void DrawContentInstall(HomeCanvas& c) const;
    std::vector<ContentBackup::Record> backups_;
    bool pruneQueueConfirm_=false;
    XboxContentPackage backupItem_{};
    std::vector<XboxContentPackage> stagedItems_,archivedItems_,disabledItems_;
    bool toggleTuConfirm_=false;
    bool restoreArchivedConfirm_=false;
    bool artPending_=false,artRemote_=false,artCover_=true;
    bool coverBatchConfirm_=false,coverBatchPending_=false;
    bool updateActive_=false,updatePending_=false,updateLaunchPending_=false,updateKnown_=false;
    bool updateReleasePending_=false,updateDownloadPending_=false,updateOnline_=false;
    DashboardUpdate::Consent updateConsent_;
    std::string updateStorage_;
    StoreItem updateItem_{};
    void RefreshDashboardUpdate();
    void DrawDashboardUpdate(HomeCanvas& c) const;
    std::vector<unsigned> coverBatch_;
    bool discSetActive_=false;
    size_t discSetRow_=0;
    XboxExecutionInfo discSetIdentity_{};
    std::vector<DiscSet::Entry> discSet_;
    void DrawDiscSet(HomeCanvas& c) const;
    void PrepareCoverBatch();
    unsigned artTitle_=0;
    ConsoleStatus status_;
    ClockWeather::Settings clockSettings_,clockDraft_;
    ClockWeather::Reading weather_;
    bool weatherPending_=false,weatherPanel_=false;
    int64_t lastWeatherAttempt_=0;
    void DrawWeatherPanel(HomeCanvas& c)const;
    InfinityThemes::Catalog installedThemes_;
    unsigned theme_=0,safeArea_=0,idleMinutes_=0,language_=0;
    AppearanceSettings appearance_,appearanceDraft_;
    unsigned initialLayout_=1,layout_=1,layoutDraft_=1;
    unsigned gridPreference_=0,gridDraft_=0;
    bool gridFilter_=false;
    bool GridListing()const;
    void DrawGameGrid(HomeCanvas& c)const;
    void DrawModernGameDetails(HomeCanvas& c)const;
    void DrawModernStore(HomeCanvas& c)const;
    bool layoutPreview_=false;
    void DrawModernHome(HomeCanvas& c,unsigned style,bool preview=false)const;
    void DrawApprovedHome(HomeCanvas& c,bool preview=false)const;
    void DrawContents(HomeCanvas&,const std::string&,int64_t)const;
    void DrawApprovedHeader(HomeCanvas& c,bool weatherFocused)const;
    std::vector<const Game*> ApprovedShelf()const;
    size_t approvedPage_=0,approvedHero_=0;
    std::string approvedReversePath_;
    std::string ReverseArtPath(const Game& game)const;
    uint64_t approvedHeroAt_=0;
    std::string approvedShortcuts_="012345",approvedDraft_;
    bool ApprovedCarouselTick(uint64_t now);
    bool PressApprovedHome(Key key);
    void OpenApprovedSlot();
    void OpenApprovedAction(int action);
    void DrawApprovedGroup(HomeCanvas& c)const;
    int approvedGroup_=-1,approvedGroupRow_=0;
    unsigned themeDraft_=0,appearanceRow_=0,settingsCategory_=0;
    unsigned languageDraft_=0,idleDraft_=0,safeAreaDraft_=0;
    bool settingsReturnHome_=false;
    bool appearanceEditor_=false;
    mutable bool wallpaperDirty_=true;
    void OpenSettings(bool returnHome);
    bool SettingsDirty()const;
    void PressAppearance(Key key);
    bool resourcesOpen_=false,resourceConfirm_=false;
    bool testingPad_=false;
    PadSample padSample_;
    PadReport padReport_;
    void DrawPadReport(HomeCanvas&)const;
    void DrawPadTest(HomeCanvas&)const;
    NavigationSettings navigation_,navigationDraft_;
    unsigned resourceGroup_=0,resourceRow_=0;
    bool settingsRail_=false,resourceRail_=false;
    bool resourceEnabled_[6]{},resourceAvailable_[6]{};
    void LoadResources();
    void PressResources(Key key);
    void DrawResources(HomeCanvas& c)const;
    void DrawAppearance(HomeCanvas& c)const;
    bool sessionExitConfirm_=false;
    void DrawConsoleStatus(HomeCanvas& c) const;
    void DrawLocalMilestones(HomeCanvas& c)const;
    bool localMilestones_=false;
    bool achievementsPage_=false,achievementDetails_=false,achievementLoaded_=false;
    bool nativeAchievements_=false,nativeTitlesLimited_=false;
    size_t nativeAchievementRow_=0;
    std::vector<std::pair<unsigned,std::string>> nativeAchievementTitles_;
    void RefreshNativeAchievementTitles();
    size_t achievementRow_=0,achievementDetailRow_=0;
    GpdAchievements::Summary achievementSummary_;
    std::vector<GpdAchievements::Achievement> achievementItems_;
    void RefreshAchievements();
    void PressAchievements(Key key);
    void DrawAchievements(HomeCanvas& c)const;
    bool saveCenter_=false,saveList_=false,saveBackups_=false,saveConfirm_=false,saveLimited_=false;
    size_t saveProfileRow_=0,saveRow_=0,saveBackupRow_=0;
    unsigned saveTitle_=0;
    std::vector<XboxSaveProfile> saveProfiles_;
    std::vector<XboxContentPackage> saveItems_;
    std::vector<ContentBackup::Record> saveRecords_;
    void RefreshSaveProfiles();
    void RefreshSaveItems();
    void RefreshSaveRecords();
    void PressSaveCenter(Key key);
    void DrawSaveCenter(HomeCanvas& c)const;
    bool powerPage_=false;
    ConsolePower::Confirmation powerConfirm_;
    bool PowerBusy()const;
    void DrawPower(HomeCanvas& c)const;
    bool unityActive_=false,unityPending_=false,unityDownloadPending_=false,unityConfirm_=false;
    UnityUpdate unityDownload_;
    int unityRow_=0;
    std::vector<UnityUpdate> unityUpdates_;
    void DrawUnity(HomeCanvas& c) const;
    int contentTab_, contentRow_;
    XboxExecutionInfo contentInfo_;
    XboxTitleMetadata detailMetadata_;
    void RefreshTitleMetadata();
    mutable std::map<std::string,std::string> artFolders_;
    mutable bool artDirty_;
    std::string ArtFolder(const Game& game) const;
    std::map<std::string,std::string> artChoices_;
    bool artEditing_;
    bool artArchiveConfirm_=false,artArchiveRestore_=false;
    int artEditRow_;
    std::string artEditFolder_, artEditId_, artDraft_;
    std::string ArtPath(const Game& game,bool cover) const;
    void DrawArtEditor(HomeCanvas& c) const;
    std::vector<XboxContentPackage> contentItems_;
    std::vector<TrainerEntry> trainers_;
    size_t fpsReferenceCount_=0;
    bool trainerConfirm_;
    void DrawTrainers(HomeCanvas& c) const;
    void OpenContent();
    size_t ContentCount() const;
    const XboxContentPackage* ContentAt(size_t index) const;
    void DrawContent(HomeCanvas& c) const;
    Section section_;
    Page page_;
    size_t Count() const;
    void Enter(Section section);
    void Rebuild();
    void Reload();
    void ScanLibrary();
    bool SaveProfile() const;
    bool Starred(const Game& game) const;
    std::vector<std::string> HomeShortcuts() const;
    const Game* Installed(const std::string& path) const;
    void DrawHome(HomeCanvas& c) const;
    void DrawSection(HomeCanvas& c) const;
};
