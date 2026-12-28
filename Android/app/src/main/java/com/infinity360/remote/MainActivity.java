package com.infinity360.remote;

import androidx.appcompat.app.AppCompatActivity;
import com.google.android.material.dialog.MaterialAlertDialogBuilder;
import com.google.android.material.bottomnavigation.BottomNavigationView;
import com.google.android.material.materialswitch.MaterialSwitch;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.graphics.Color;
import android.graphics.Typeface;
import android.os.Bundle;
import android.os.Build;
import android.text.InputType;
import android.view.Gravity;
import android.view.View;
import android.view.WindowInsets;
import android.widget.*;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

public final class MainActivity extends AppCompatActivity {
    private static final int PANEL=NativeUi.NORMAL, ACCENT=NativeUi.EMPHASIS, TEXT=NativeUi.NORMAL, MUTED=NativeUi.SECONDARY;
    private EditText consoleIp,phoneIp,key;
    private TextView status,monitor,catalogResult,downloads,storeResult;
    private LinearLayout downloadCards,deviceCards;
    private TextView deviceStatus,downloadHistory;
    private EditText storeQuery;
    private LinearLayout storeCards;
    private final CatalogPages storePages=new CatalogPages(), catalogPages=new CatalogPages();
    private Pager catalogPager,storePager,downloadPager;
    private int downloadOffset,downloadNext=-1;
    private long sessionGeneration;
    private MaterialSwitch autoRefresh;
    private String storeActiveQuery="";
    private LinearLayout catalogCards;
    private EditText catalogQuery;
    private boolean tvCatalog=false;
    private String activeQuery="";
    private LinearLayout content;
    private final LinearLayout[] screens=new LinearLayout[6];
    private TextView homeConsole,homeMetrics,screenTitle,connectionState;
    private ProgressBar requestProgress;
    private LinearLayout generalPad,iptvPad;
    private Button xboxMode,iptvMode;
    private boolean tvControls=false;
    private long verifiedAt=0;
    private String verifiedHost="",verifiedKey="";
    private boolean metricReady=false;
    private String metricHost="",metricKey="";
    private BottomNavigationView navigation;
    private ScrollView scroll;
    private int activeScreen=0;
    private boolean foreground=false,autoDownloads=false;
    private final android.os.Handler pollHandler=new android.os.Handler(android.os.Looper.getMainLooper());
    private final Runnable downloadPoll=new Runnable(){
        @Override public void run(){
            if(!foreground||!autoDownloads||activeScreen!=2)return;
            if(!busy&&RemoteProtocol.privateIp(consoleIp.getText().toString().trim())&&RemoteProtocol.validKey(key.getText().toString().trim()))refreshDownloads();
            pollHandler.postDelayed(this,5000);
        }
    };
    private void updateDownloadPolling(){
        pollHandler.removeCallbacks(downloadPoll);
        if(foreground&&autoDownloads&&activeScreen==2)pollHandler.postDelayed(downloadPoll,5000);
    }
    private final class Pager {
        final LinearLayout row=new LinearLayout(MainActivity.this);
        final Button back,forward;
        final TextView position=text("",14,MUTED);

        Pager(Runnable previous,Runnable next){
            row.setGravity(Gravity.CENTER_VERTICAL);
            back=button(getString(R.string.previous_page),PANEL,previous);
            forward=button(getString(R.string.next_page),PANEL,next);
            row.addView(back,new LinearLayout.LayoutParams(0,-2,1));
            position.setPadding(dp(8),0,dp(8),0);
            row.addView(position);
            row.addView(forward,new LinearLayout.LayoutParams(0,-2,1));
            content.addView(row,new LinearLayout.LayoutParams(-1,-2));
            hide();
        }
        void hide(){row.setVisibility(View.GONE);}
        void show(int page,boolean more){
            position.setText(getString(R.string.page_number,page));
            back.setEnabled(page>1);
            forward.setEnabled(more);
            row.setVisibility(page>1||more?View.VISIBLE:View.GONE);
        }
    }
    private void revealResults(View heading){
        heading.post(()->{
            if(heading.isShown())scroll.smoothScrollTo(0,heading.getTop());
        });
    }
    private void showScreen(int index){
        activeScreen=index;
        for(int i=0;i<screens.length;i++)if(screens[i]!=null)screens[i].setVisibility(i==index?View.VISIBLE:View.GONE);
        RemoteNavigation.select(navigation,index);
        if(screenTitle!=null)screenTitle.setText(getString(new int[]{R.string.nav_control,R.string.nav_catalog,R.string.nav_system,R.string.nav_connection,R.string.nav_store,R.string.nav_home}[index]));
        updateConnectionState();
        if(index==5)updateHomeConsole();
        if(scroll!=null){scroll.scrollTo(0,0);scroll.post(()->scroll.scrollTo(0,0));}
        updateDownloadPolling();
    }
    private LinearLayout screen(LinearLayout root,int index){LinearLayout panel=new LinearLayout(this);panel.setOrientation(LinearLayout.VERTICAL);panel.setId(new int[]{R.id.screen_control,R.id.screen_catalog,R.id.screen_system,R.id.screen_connection,R.id.screen_store,R.id.screen_home}[index]);root.addView(panel);screens[index]=panel;return panel;}
    private final ExecutorService worker=Executors.newSingleThreadExecutor();
    private boolean busy=false;
    private int dp(float n){return Math.round(n*getResources().getDisplayMetrics().density);}
    private TextView text(String s,int size,int role){return NativeUi.text(this,s,size,role);}
    private void label(String s){TextView v=text(s,14,MUTED);v.setPadding(0,dp(12),0,dp(4));content.addView(v);}
    private EditText field(String hint,int type){EditText v=NativeUi.field(this,hint,type);content.addView(v,new LinearLayout.LayoutParams(-1,-2));return v;}
    private Button button(String label,int role,Runnable action){return NativeUi.button(this,label,role,action);}
    private void row(String[] labels,String[] commands){LinearLayout row=new LinearLayout(this);row.setOrientation(LinearLayout.HORIZONTAL);for(int i=0;i<labels.length;i++){final String cmd=commands[i];View b=cmd==null?new View(this):button(labels[i],cmd.equals("accept")?ACCENT:PANEL,()->send(cmd));if(b instanceof Button){Button control=(Button)b;control.setMinHeight(dp(56));control.setTextSize(cmd.equals("accept")||cmd.equals("back")?20:14);if(cmd.equals("accept")||cmd.equals("back")){int tint=Color.parseColor(cmd.equals("accept")?"#107C10":"#B92D35");control.setBackgroundTintList(android.content.res.ColorStateList.valueOf(tint));control.setTextColor(Color.WHITE);}if(cmd.equals("up")||cmd.equals("down")||cmd.equals("left")||cmd.equals("right"))control.setContentDescription(getString(cmd.equals("up")?R.string.direction_up:cmd.equals("down")?R.string.direction_down:cmd.equals("left")?R.string.direction_left:R.string.direction_right));}LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(0,-2,1);lp.setMargins(dp(3),dp(3),dp(3),dp(3));row.addView(b,lp);}content.addView(row);}
    @Override public void onCreate(Bundle saved){
        RemoteNavigation.applyTheme(this);
        super.onCreate(saved);
        LinearLayout outer=new LinearLayout(this);outer.setOrientation(LinearLayout.VERTICAL);
        setContentView(outer);NativeUi.insets(outer);
        NativeUi.appHeader(this,outer,getString(R.string.remote_title),()->showScreen(3));
        LinearLayout info=new LinearLayout(this);info.setOrientation(LinearLayout.HORIZONTAL);info.setGravity(Gravity.CENTER_VERTICAL);info.setPadding(dp(16),dp(5),dp(16),dp(4));
        screenTitle=text("",22,TEXT);screenTitle.setTypeface(null,Typeface.BOLD);info.addView(screenTitle,new LinearLayout.LayoutParams(0,-2,1));
        connectionState=text(getString(R.string.session_offline),12,MUTED);info.addView(connectionState);connectionState.setOnClickListener(v->showScreen(3));outer.addView(info);
        status=text(getString(R.string.connect_hint),12,MUTED);status.setPadding(dp(16),dp(3),dp(16),dp(5));status.setMaxLines(3);status.setAccessibilityLiveRegion(View.ACCESSIBILITY_LIVE_REGION_POLITE);outer.addView(status);
        requestProgress=new com.google.android.material.progressindicator.LinearProgressIndicator(this);requestProgress.setIndeterminate(true);requestProgress.setVisibility(View.GONE);outer.addView(requestProgress,new LinearLayout.LayoutParams(-1,dp(4)));
        status.addTextChangedListener(new android.text.TextWatcher(){
            public void beforeTextChanged(CharSequence s,int start,int count,int after){}
            public void onTextChanged(CharSequence s,int start,int before,int count){requestProgress.setVisibility(busy?View.VISIBLE:View.GONE);}
            public void afterTextChanged(android.text.Editable e){}
        });
        navigation=RemoteNavigation.create(this);
        scroll=new ScrollView(this);scroll.setFillViewport(true);outer.addView(scroll,new LinearLayout.LayoutParams(-1,0,1));
        outer.addView(navigation,new LinearLayout.LayoutParams(-1,-2));
        content=new LinearLayout(this);content.setOrientation(LinearLayout.VERTICAL);content.setPadding(dp(16),dp(8),dp(16),dp(24));scroll.addView(content);
        final LinearLayout root=content;
        root.setFocusableInTouchMode(true);root.requestFocus();
        content=screen(root,3);
        label(getString(R.string.xbox_ip));consoleIp=field("192.168.x.x",InputType.TYPE_CLASS_TEXT|InputType.TYPE_TEXT_VARIATION_URI);
        consoleIp.setText(getPreferences(MODE_PRIVATE).getString("console_ip",""));
        label(getString(R.string.pair_key));key=field(getString(R.string.hex_key),InputType.TYPE_CLASS_TEXT|InputType.TYPE_TEXT_VARIATION_PASSWORD);key.setFilters(new android.text.InputFilter[]{new android.text.InputFilter.LengthFilter(32)});
        content.addView(button(getString(R.string.verify_connection),ACCENT,()->send("status")),new LinearLayout.LayoutParams(-1,-2));
        content.addView(button(getString(R.string.session_disconnect),PANEL,this::disconnectSession),new LinearLayout.LayoutParams(-1,-2));
        android.text.TextWatcher credentialWatcher=new android.text.TextWatcher(){
            public void beforeTextChanged(CharSequence s,int start,int count,int after){}
            public void onTextChanged(CharSequence s,int start,int before,int count){resetSession();}
            public void afterTextChanged(android.text.Editable e){}
        };consoleIp.addTextChangedListener(credentialWatcher);key.addTextChangedListener(credentialWatcher);
        content=screen(root,2);
        label(getString(R.string.files_ftp));
        Button ftpButton=button(getString(R.string.ftp_title),ACCENT,this::openFtp);
        ftpButton.setId(R.id.remote_ftp_button);
        content.addView(ftpButton,new LinearLayout.LayoutParams(-1,-2));
        label(getString(R.string.monitor));
        monitor=text(getString(R.string.no_readings),15,TEXT);monitor.setPadding(dp(14),dp(14),dp(14),dp(14));content.addView(monitor);
        content.addView(button(getString(R.string.query_metrics),PANEL,()->refreshMonitor()),new LinearLayout.LayoutParams(-1,-2));
        label(getString(R.string.downloads));
        downloads=text(getString(R.string.no_query),14,TEXT);downloads.setPadding(dp(14),dp(14),dp(14),dp(14));content.addView(downloads);
        content.addView(button(getString(R.string.query_queue),PANEL,()->refreshDownloads()),new LinearLayout.LayoutParams(-1,-2));
        autoRefresh=new MaterialSwitch(this);autoRefresh.setText(getString(R.string.auto_refresh));autoRefresh.setChecked(false);
        autoRefresh.setOnCheckedChangeListener((view,enabled)->{autoDownloads=enabled;updateDownloadPolling();});
        content.addView(autoRefresh);
        content.addView(button(getString(R.string.start_queue),ACCENT,()->confirmQueueCommand("storestart",getString(R.string.queue_start_title),getString(R.string.queue_start_note))),new LinearLayout.LayoutParams(-1,-2));
        content.addView(button(getString(R.string.pause_download),PANEL,()->confirmQueueCommand("storepause",getString(R.string.queue_pause_title),getString(R.string.queue_pause_note))),new LinearLayout.LayoutParams(-1,-2));
        downloadCards=new LinearLayout(this);downloadCards.setOrientation(LinearLayout.VERTICAL);content.addView(downloadCards);
        downloadPager=new Pager(()->loadDownloads(downloadOffset-RemoteProtocol.DOWNLOAD_PAGE,true),
            ()->loadDownloads(downloadNext,true));
        downloadHistory=text("",14,MUTED);
        downloadHistory.setPadding(dp(12),dp(12),dp(12),dp(12));
        content.addView(downloadHistory);
        content=screen(root,1);
        label(getString(R.string.library));
        catalogQuery=field(getString(R.string.search_catalog),InputType.TYPE_CLASS_TEXT);
        LinearLayout catalogTabs=new LinearLayout(this);catalogTabs.setOrientation(LinearLayout.HORIZONTAL);
        Button games=button(getString(R.string.query_games),ACCENT,()->loadCatalog(false,0));
        Button channels=button(getString(R.string.query_channels),PANEL,()->loadCatalog(true,0));
        catalogTabs.addView(games,new LinearLayout.LayoutParams(0,-2,1));catalogTabs.addView(channels,new LinearLayout.LayoutParams(0,-2,1));content.addView(catalogTabs);
        searchAction(catalogQuery,()->loadCatalog(tvCatalog,0));
        catalogResult=text(getString(R.string.no_query),15,TEXT);catalogResult.setPadding(dp(14),dp(14),dp(14),dp(14));content.addView(catalogResult);
        catalogCards=new LinearLayout(this);catalogCards.setOrientation(LinearLayout.VERTICAL);content.addView(catalogCards);
        catalogPager=new Pager(()->loadCatalog(tvCatalog,catalogPages.previous()),()->loadCatalog(tvCatalog,catalogPages.next()));
        content=screen(root,4);
        label("INFINITY Store");
        deviceStatus=text("Destino: consulte os dispositivos do Xbox.",14,MUTED);content.addView(deviceStatus);
        content.addView(button(getString(R.string.query_disks),PANEL,()->loadDevices()),new LinearLayout.LayoutParams(-1,-2));
        deviceCards=new LinearLayout(this);deviceCards.setOrientation(LinearLayout.VERTICAL);content.addView(deviceCards);
        storeQuery=field(getString(R.string.search_store),InputType.TYPE_CLASS_TEXT);
        content.addView(button(getString(R.string.query_store),ACCENT,()->loadStore(0)),new LinearLayout.LayoutParams(-1,-2));
        searchAction(storeQuery,()->loadStore(0));
        storeResult=text("Catálogo autorizado do console. Nenhum pacote é baixado no celular.",14,MUTED);content.addView(storeResult);
        storeCards=new LinearLayout(this);storeCards.setOrientation(LinearLayout.VERTICAL);content.addView(storeCards);
        storePager=new Pager(()->loadStore(storePages.previous()),()->loadStore(storePages.next()));
        content.addView(button(getString(R.string.follow_downloads),PANEL,()->{showScreen(2);refreshDownloads();}),new LinearLayout.LayoutParams(-1,-2));
        content=screen(root,0);
        LinearLayout modes=new LinearLayout(this);modes.setOrientation(LinearLayout.HORIZONTAL);
        xboxMode=button(getString(R.string.mode_xbox),ACCENT,()->setControlMode(false));
        iptvMode=button(getString(R.string.mode_iptv),PANEL,()->setControlMode(true));
        modes.addView(xboxMode,new LinearLayout.LayoutParams(0,-2,1));modes.addView(iptvMode,new LinearLayout.LayoutParams(0,-2,1));content.addView(modes);
        generalPad=new LinearLayout(this);generalPad.setOrientation(LinearLayout.VERTICAL);content.addView(generalPad);
        iptvPad=new LinearLayout(this);iptvPad.setOrientation(LinearLayout.VERTICAL);content.addView(iptvPad);
        content=generalPad;content=controlPanel(R.string.general_nav);
        row(new String[]{"LB",getString(R.string.guide_action),"RB"},new String[]{"pageup","guide","pagedown"});
        row(new String[]{null,"▲",null},new String[]{null,"up",null});
        row(new String[]{"◀","A","▶"},new String[]{"left","accept","right"});
        row(new String[]{null,"▼",null},new String[]{null,"down",null});
        row(new String[]{"B",getString(R.string.favorite_action),getString(R.string.refresh_action)},new String[]{"back","favorite","refresh"});
        content=iptvPad;content=controlPanel(R.string.iptv_controls);
        row(new String[]{getString(R.string.channels_action),"▲",getString(R.string.quality_action)},new String[]{"channels","up","quality"});
        row(new String[]{"◀","A","▶"},new String[]{"left","accept","right"});
        row(new String[]{"Vol −","▼","Vol +"},new String[]{"quieter","down","louder"});
        row(new String[]{getString(R.string.mute_action)},new String[]{"mute"});
        Button exit=button(getString(R.string.exit_iptv),PANEL,()->new MaterialAlertDialogBuilder(this).setTitle(R.string.exit_iptv).setMessage(R.string.exit_iptv_message).setNegativeButton(getString(R.string.cancel),null).setPositiveButton(R.string.exit_confirm,(d,w)->send("back")).show());content.addView(exit,new LinearLayout.LayoutParams(-1,-2));
        setControlMode(false);
        content=screens[3];
        label(getString(R.string.preferences_title));
        content.addView(button(getString(R.string.home_theme),PANEL,()->{if(!busy)new MaterialAlertDialogBuilder(this).setTitle(R.string.home_theme).setItems(new String[]{getString(R.string.system_default),getString(R.string.theme_dark),getString(R.string.theme_light)},(d,w)->RemoteNavigation.theme(this,w)).show();}));
        content.addView(text(getString(R.string.language_note),13,MUTED));
        content.addView(button(getString(R.string.language),PANEL,()->{
            if(busy)return;
            new MaterialAlertDialogBuilder(this).setTitle(R.string.language)
                .setItems(new String[]{getString(R.string.system_default),"Português","English","Español"},(d,w)->RemoteNavigation.locale(w)).show();
        }),new LinearLayout.LayoutParams(-1,-2));
        label(getString(R.string.manual_pair));
        phoneIp=field(getString(R.string.phone_ip),InputType.TYPE_CLASS_TEXT|InputType.TYPE_TEXT_VARIATION_URI);
        content.addView(button(getString(R.string.find_phone),PANEL,()->findLocalIp()),new LinearLayout.LayoutParams(-1,-2));
        content.addView(button(getString(R.string.find_xbox),ACCENT,()->discoverConsole()),new LinearLayout.LayoutParams(-1,-2));
        content.addView(button(getString(R.string.export_pair),PANEL,()->exportPairing()),new LinearLayout.LayoutParams(-1,-2));
        content.addView(button(getString(R.string.new_key),PANEL,()->{key.setText(RemoteProtocol.newKey());status.setText(R.string.key_generated);}),new LinearLayout.LayoutParams(-1,-2));
        content.addView(button(getString(R.string.copy_config),PANEL,()->copyConfig()),new LinearLayout.LayoutParams(-1,-2));
        TextView note=text("Salve as duas linhas em cloud360-remote.txt na pasta de dados do Xbox. Para navegar na dashboard, crie enable-dashboard-remote.txt com ENABLE-DASHBOARD-REMOTE e reinicie a dashboard. HTTP local sem criptografia: use somente Wi-Fi confiável. A chave fica apenas na memória do aplicativo.",13,MUTED);note.setPadding(0,dp(12),0,0);content.addView(note);
        content.addView(button(getString(R.string.about_remote),PANEL,this::aboutRemote),new LinearLayout.LayoutParams(-1,-2));
        content=screen(root,5);buildHome();
        content=root;
        int initial=saved==null?5:saved.getInt("active_screen",5);
        showScreen(initial>=0&&initial<screens.length?initial:5);
        setControlMode(saved!=null&&saved.getBoolean("tv_controls",false));
        navigation.setOnItemSelectedListener(item->{int index=RemoteNavigation.index(item.getItemId());if(index<0)return false;if(index!=activeScreen)showScreen(index);return true;});
        getOnBackPressedDispatcher().addCallback(this,new androidx.activity.OnBackPressedCallback(true){
            @Override public void handleOnBackPressed(){if(activeScreen!=5)showScreen(5);else finish();}
        });
    }
    @Override protected void onSaveInstanceState(Bundle out){
        super.onSaveInstanceState(out);out.putInt("active_screen",activeScreen);out.putBoolean("tv_controls",tvControls);
    }
    private void searchAction(EditText field,Runnable action){
        field.setImeOptions(android.view.inputmethod.EditorInfo.IME_ACTION_SEARCH);
        field.setOnEditorActionListener((v,id,event)->{if(id!=android.view.inputmethod.EditorInfo.IME_ACTION_SEARCH)return false;
            ((android.view.inputmethod.InputMethodManager)getSystemService(INPUT_METHOD_SERVICE)).hideSoftInputFromWindow(v.getWindowToken(),0);v.clearFocus();action.run();return true;});
    }
    private void setControlMode(boolean tv){
        tvControls=tv;if(generalPad==null)return;
        generalPad.setVisibility(tv?View.GONE:View.VISIBLE);iptvPad.setVisibility(tv?View.VISIBLE:View.GONE);
        xboxMode.setSelected(!tv);iptvMode.setSelected(tv);
        xboxMode.setEnabled(tv);iptvMode.setEnabled(!tv);
    }
    private boolean sessionMatches(String host,String secret){
        return consoleIp!=null&&key!=null&&host.equals(consoleIp.getText().toString().trim())&&secret.equals(key.getText().toString().trim());
    }
    private void updateConnectionState(){
        if(connectionState==null||consoleIp==null||key==null)return;
        boolean verified=verifiedAt>0&&sessionMatches(verifiedHost,verifiedKey);
        boolean configured=RemoteProtocol.privateIp(consoleIp.getText().toString().trim())&&RemoteProtocol.validKey(key.getText().toString().trim());
        connectionState.setText(getString(verified?R.string.session_verified:configured?R.string.session_configured:R.string.session_offline));
        connectionState.setTextColor(NativeUi.themeColor(this,verified?com.google.android.material.R.attr.colorPrimary:com.google.android.material.R.attr.colorOnSurfaceVariant));
    }
    private void recordVerification(String host,String secret,boolean success){
        if(!sessionMatches(host,secret))return;
        verifiedAt=success?android.os.SystemClock.elapsedRealtime():0;verifiedHost=success?host:"";verifiedKey=success?secret:"";updateConnectionState();
    }
    private void clearStore(){
        storePages.clear();
        downloadOffset=0;
        downloadNext=-1;
        storePager.hide();
        downloadPager.hide();
        storeCards.removeAllViews();
        deviceCards.removeAllViews();
        downloadCards.removeAllViews();
        storeResult.setText(R.string.no_query);
        downloads.setText(R.string.no_query);
        downloadHistory.setText("");
        deviceStatus.setText(R.string.no_query);
    }
    private void resetSession(){
        ++sessionGeneration;
        verifiedAt=0;
        metricReady=false;
        verifiedHost=verifiedKey=metricHost=metricKey="";
        if(autoRefresh!=null)autoRefresh.setChecked(false);
        if(catalogPager!=null){
            catalogPages.clear();
            catalogPager.hide();
            catalogCards.removeAllViews();
            catalogResult.setText(R.string.no_query);
            monitor.setText(R.string.no_readings);
            activeQuery=storeActiveQuery="";
            clearStore();
        }
        status.setText(R.string.connect_hint);
        updateConnectionState();
        updateHomeConsole();
    }
    private boolean finishRequest(long generation){
        if(isDestroyed())return false;
        busy=false;
        requestProgress.setVisibility(View.GONE);
        return generation==sessionGeneration;
    }
    private void disconnectSession(){
        key.setText("");
        phoneIp.setText("");
        catalogQuery.setText("");
        storeQuery.setText("");
        status.setText(R.string.session_disconnected);
    }
    private void aboutRemote(){
        String version="";try{version=getPackageManager().getPackageInfo(getPackageName(),0).versionName;}catch(Exception ignored){}
        new MaterialAlertDialogBuilder(this).setTitle(getString(R.string.remote_title)).setMessage("V"+version+"\n\n"+getString(R.string.about_remote_message)).setPositiveButton(android.R.string.ok,null).show();
    }
    private void openFtp(){
        if(busy)return;
        android.content.Intent intent=new android.content.Intent(this,FtpActivity.class);
        intent.putExtra("console_ip",consoleIp.getText().toString().trim());startActivity(intent);
    }
    private void updateHomeConsole(){
        if(homeConsole==null)return;
        String ip=consoleIp.getText().toString().trim();
        boolean valid=RemoteProtocol.privateIp(ip)&&RemoteProtocol.validKey(key.getText().toString().trim());
        boolean verified=valid&&metricReady&&ip.equals(metricHost)&&key.getText().toString().trim().equals(metricKey);
        homeConsole.setText(getString(R.string.home_connection,verified?getString(R.string.home_last_verified):getString(valid?R.string.home_ready:R.string.home_not_paired),ip.isEmpty()?getString(R.string.home_no_ip):ip));
        if(!verified&&homeMetrics!=null)homeMetrics.setText(getString(R.string.no_readings));
    }
    private void homeTile(LinearLayout row,int icon,int title,Runnable action){
        com.google.android.material.card.MaterialCardView card=NativeUi.card(this);
        LinearLayout inside=new LinearLayout(this);inside.setOrientation(LinearLayout.VERTICAL);inside.setPadding(dp(14),dp(16),dp(14),dp(12));
        ImageView image=new ImageView(this);image.setImageResource(icon);image.setColorFilter(NativeUi.themeColor(this,com.google.android.material.R.attr.colorPrimary));image.setContentDescription(null);
        inside.addView(image,new LinearLayout.LayoutParams(dp(32),dp(32)));
        TextView name=text(getString(title),16,TEXT);name.setPadding(0,dp(10),0,0);inside.addView(name);
        card.addView(inside);card.setClickable(true);card.setFocusable(true);card.setContentDescription(getString(title));card.setOnClickListener(v->action.run());
        LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(0,-1,1);lp.setMargins(dp(4),dp(4),dp(4),dp(4));row.addView(card,lp);
    }
    private LinearLayout controlPanel(int title){
        com.google.android.material.card.MaterialCardView card=NativeUi.card(this);
        LinearLayout panel=new LinearLayout(this);panel.setOrientation(LinearLayout.VERTICAL);panel.setPadding(dp(10),dp(10),dp(10),dp(10));
        TextView heading=text(getString(title),18,TEXT);heading.setTypeface(null,Typeface.BOLD);heading.setPadding(dp(4),dp(2),0,dp(8));panel.addView(heading);
        card.addView(panel);LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,-2);lp.setMargins(0,dp(8),0,dp(8));content.addView(card,lp);return panel;
    }
    private void buildHome(){
        TextView heading=text(getString(R.string.home_subtitle),14,MUTED);heading.setPadding(0,0,0,dp(8));content.addView(heading);
        com.google.android.material.card.MaterialCardView device=NativeUi.card(this);
        LinearLayout inside=new LinearLayout(this);inside.setOrientation(LinearLayout.VERTICAL);inside.setPadding(dp(16),dp(16),dp(16),dp(16));
        inside.addView(text("Xbox 360",23,TEXT));homeConsole=text("",14,ACCENT);inside.addView(homeConsole);
        homeMetrics=text(getString(R.string.no_readings),14,MUTED);homeMetrics.setPadding(0,dp(10),0,dp(8));inside.addView(homeMetrics);
        inside.addView(button(getString(R.string.query_metrics),ACCENT,()->{
            if(!RemoteProtocol.privateIp(consoleIp.getText().toString().trim())||!RemoteProtocol.validKey(key.getText().toString().trim())){showScreen(3);return;}
            refreshMonitor();
        }));device.addView(inside);content.addView(device,new LinearLayout.LayoutParams(-1,-2));
        label(getString(R.string.home_shortcuts));
        LinearLayout row1=new LinearLayout(this),row2=new LinearLayout(this),row3=new LinearLayout(this);
        homeTile(row1,R.drawable.nav_control,R.string.nav_control,()->{showScreen(0);setControlMode(false);});
        homeTile(row1,R.drawable.nav_tv,R.string.home_iptv,()->{showScreen(0);setControlMode(true);});
        homeTile(row2,R.drawable.nav_catalog,R.string.home_library,()->{showScreen(1);loadCatalog(false,0);});
        homeTile(row2,R.drawable.nav_store,R.string.nav_store,()->showScreen(4));
        homeTile(row3,R.drawable.nav_folder,R.string.ftp_title,this::openFtp);
        homeTile(row3,R.drawable.nav_download,R.string.home_downloads,()->{showScreen(2);refreshDownloads();});
        content.addView(row1);content.addView(row2);content.addView(row3);
        updateHomeConsole();
    }
    private String size(org.json.JSONObject data,String name)throws org.json.JSONException{
        if(data.isNull(name))return "Indisponível";
        long value=data.getLong(name);if(value<0)return "Indisponível";
        return android.text.format.Formatter.formatFileSize(this,value);
    }
    private String formatSnapshot(String raw)throws Exception{
        org.json.JSONObject data=new org.json.JSONObject(raw);
        if(data.optInt("schema")!=1)throw new java.io.IOException("Versão incompatível");
        StringBuilder out=new StringBuilder(data.optString("mode").equals("iptv")?"Modo IPTV":"Modo dashboard");
        out.append("\nJogos: ").append(data.getLong("games")).append("  |  Apps: ").append(data.getLong("apps"));
        out.append("\nNotificações não lidas: ").append(data.getLong("notifications"));
        out.append("\nTransferências: ").append(data.getBoolean("transfer_active")?"Ativas":getString(R.string.transfer_idle));
        out.append("\nEtapas na fila local: ").append(data.getLong("queue_steps"));
        out.append("\nRAM física: ").append(size(data,"memory_total"));
        out.append("\nRAM disponível ao título: ").append(size(data,"memory_title_free"));
        org.json.JSONArray temps=data.getJSONArray("temperatures");String[] names={"CPU","GPU","EDRAM","Chassi"};
        for(int i=0;i<4;i++){out.append("\n").append(names[i]).append(": ");
            if(temps.isNull(i))out.append("Indisponível");
            else{int reading=temps.getInt(i);out.append(reading>=10&&reading<=1250?String.format(java.util.Locale.getDefault(),"%.1f °C",reading/10.0):"Indisponível");}}
        org.json.JSONArray disks=data.getJSONArray("storage_cached");
        out.append("\n\nArmazenamento (última consulta da dashboard)");
        if(disks.length()==0)out.append("\nSem leitura");
        for(int i=0;i<Math.min(16,disks.length());i++){org.json.JSONObject d=disks.getJSONObject(i);out.append("\nUnidade ").append(d.getInt("slot")).append(": ").append(size(d,"free")).append(" livres / ").append(size(d,"capacity"));}
        return out.toString();
    }
    private void loadCatalog(boolean tv,int requested){
        if(busy)return;
        String ip=consoleIp.getText().toString().trim(),secret=key.getText().toString().trim();
        if(!RemoteProtocol.privateIp(ip)||!RemoteProtocol.validKey(secret)){status.setText(R.string.check_address);return;}
        if(requested<0)return;
        final String query=catalogQuery.getText().toString().trim();
        final int offset=tv==tvCatalog&&query.equals(activeQuery)?requested:0;
        if(query.getBytes(java.nio.charset.StandardCharsets.UTF_8).length>64){status.setText(R.string.query_too_long);return;}
        final long generation=sessionGeneration;
        busy=true;status.setText(R.string.loading_catalog);
        worker.execute(()->{
            String result;int next=-1;boolean success=false;org.json.JSONArray data=new org.json.JSONArray();
            try{
                org.json.JSONObject page=new org.json.JSONObject(RemoteProtocol.catalog(ip,secret,tv,offset,query));
                if(page.optInt("schema")!=1)throw new java.io.IOException("Versão incompatível");
                org.json.JSONArray rows=page.getJSONArray("items");if(rows.length()>16)throw new java.io.IOException("Página inválida");
                data=rows;
                if(!page.isNull("next")){next=page.getInt("next");if(next<=offset||next>999999)throw new java.io.IOException("Cursor inválido");}
                result=getString(R.string.catalog_summary,getString(tv?R.string.tv_live:R.string.home_library),rows.length());success=true;
            }catch(Exception e){result=getString(R.string.catalog_failed);}
            final String message=result;final int cursor=next;final boolean ok=success;final org.json.JSONArray items=data;
            runOnUiThread(()->{
                if(!finishRequest(generation))return;
                if(!ok){status.setText(message);return;}
                catalogPages.received(offset,cursor);
                tvCatalog=tv;
                activeQuery=query;
                catalogResult.setText(items.length()==0?getString(cursor<0?R.string.no_matches:R.string.more_matches):message);
                renderCatalog(items,tv,ip,secret);
                catalogPager.show(catalogPages.number(),cursor>=0);
                revealResults(catalogResult);
                status.setText(cursor<0?R.string.end_results:R.string.page_received);
            });
        });
    }
    private void renderCatalog(org.json.JSONArray items,boolean tv,String ip,String secret){
        catalogCards.removeAllViews();
        for(int i=0;i<items.length();i++){
            org.json.JSONObject item=items.optJSONObject(i);if(item==null)continue;
            LinearLayout card=new LinearLayout(this);card.setOrientation(LinearLayout.VERTICAL);NativeUi.separated(this,card);card.setPadding(dp(12),dp(12),dp(12),dp(12));
            LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,-2);lp.setMargins(0,dp(8),0,0);catalogCards.addView(card,lp);
            final String name=item.optString("name"),id=item.optString("id");
            TextView title=text((item.optBoolean("favorite")?"★ ":"")+name,18,TEXT);title.setTypeface(null,Typeface.BOLD);card.addView(title);
            if(!tv&&id.matches("[1-9][0-9]{0,19}")){
                ImageView cover=new ImageView(this);cover.setScaleType(ImageView.ScaleType.FIT_CENTER);cover.setVisibility(View.GONE);card.addView(cover,new LinearLayout.LayoutParams(-1,dp(150)));
                card.addView(button(getString(R.string.load_cover),PANEL,()->loadArt(id,ip,secret,cover,false)));
            }
            if(tv){
                card.addView(text(item.optString("group"),13,MUTED));
                if(!item.optString("current").isEmpty())card.addView(text(getString(R.string.tv_now,item.optString("current")),14,ACCENT));
                if(!item.optString("next").isEmpty())card.addView(text(getString(R.string.tv_next,item.optString("next")),14,MUTED));
                if(id.matches("[1-9][0-9]{0,19}")){
                    ImageView logo=new ImageView(this);logo.setScaleType(ImageView.ScaleType.FIT_CENTER);logo.setVisibility(View.GONE);card.addView(logo,new LinearLayout.LayoutParams(-1,dp(88)));
                    Button load=button(getString(R.string.load_logo),PANEL,()->loadArt(id,ip,secret,logo,true));card.addView(load);
                }
                if(id.matches("[1-9][0-9]{0,19}"))card.addView(button(getString(R.string.watch_on_console),ACCENT,()->{
                    if(!consoleIp.getText().toString().trim().equals(ip)||!key.getText().toString().trim().equals(secret)){status.setText(R.string.connection_changed);return;}
                    new MaterialAlertDialogBuilder(this).setTitle(getString(R.string.switch_channel)).setMessage(name).setNegativeButton(getString(R.string.cancel),null).setPositiveButton(getString(R.string.watch),(d,w)->send("tune/"+id)).show();
                }));
            }
        }
    }
    private void loadArt(String id,String ip,String secret,ImageView target,boolean tv){
        if(busy)return;
        if(!consoleIp.getText().toString().trim().equals(ip)||!key.getText().toString().trim().equals(secret)){status.setText(R.string.connection_changed);return;}
        final long generation=sessionGeneration;
        busy=true;status.setText(R.string.loading_image);
        worker.execute(()->{
            android.graphics.Bitmap bitmap=null;String result=getString(R.string.image_missing);
            try{
                org.json.JSONObject obj=new org.json.JSONObject(RemoteProtocol.art(ip,secret,id,tv));
                final int width=tv?32:20,height=tv?18:30;
                if(obj.optBoolean("available")&&obj.getInt("w")==width&&obj.getInt("h")==height){
                    String raw=obj.getString("rgba");if(raw.length()!=width*height*8||!raw.matches("[a-f0-9]+"))throw new java.io.IOException("Imagem inválida");
                    int[] pixels=new int[width*height];for(int i=0;i<pixels.length;i++){
                        int p=i*8;int r=Integer.parseInt(raw.substring(p,p+2),16),g=Integer.parseInt(raw.substring(p+2,p+4),16),b=Integer.parseInt(raw.substring(p+4,p+6),16),a=Integer.parseInt(raw.substring(p+6,p+8),16);
                        pixels[i]=android.graphics.Color.argb(a,r,g,b);}
                    bitmap=android.graphics.Bitmap.createBitmap(pixels,width,height,android.graphics.Bitmap.Config.ARGB_8888);result=getString(R.string.image_loaded);
                }
            }catch(Exception e){result=getString(R.string.image_failed);}
            final android.graphics.Bitmap image=bitmap;final String message=result;
            runOnUiThread(()->{if(!finishRequest(generation))return;if(image!=null&&target.isAttachedToWindow()){target.setImageBitmap(image);target.setVisibility(View.VISIBLE);}status.setText(message);});
        });
    }
    private void loadDevices(){
        if(busy)return;
        final String ip=consoleIp.getText().toString().trim(),secret=key.getText().toString().trim();
        if(!RemoteProtocol.privateIp(ip)||!RemoteProtocol.validKey(secret)){status.setText(R.string.check_address);return;}
        final long generation=sessionGeneration;
        busy=true;status.setText(R.string.loading_storage);
        worker.execute(()->{
            org.json.JSONArray rows=new org.json.JSONArray();String selected="";boolean ok=false;
            try{
                org.json.JSONObject obj=new org.json.JSONObject(RemoteProtocol.devices(ip,secret));
                if(obj.optInt("schema")!=1)throw new java.io.IOException("Versão incompatível");
                rows=obj.getJSONArray("items");if(rows.length()>5)throw new java.io.IOException("Resposta inválida");
                selected=obj.getString("selected");ok=true;
            }catch(Exception e){}
            final org.json.JSONArray data=rows;final String current=selected;final boolean success=ok;
            runOnUiThread(()->{if(!finishRequest(generation))return;deviceCards.removeAllViews();
                deviceStatus.setText(success?getString(R.string.storage_selected,current):getString(R.string.storage_missing));
                if(success)for(int i=0;i<data.length();i++){
                    org.json.JSONObject item=data.optJSONObject(i);if(item==null)continue;
                    final String id=item.optString("id"),label=item.optString("label");
                    if(!id.matches("local|hdd|usb[012]"))continue;
                    LinearLayout card=new LinearLayout(this);card.setOrientation(LinearLayout.VERTICAL);NativeUi.separated(this,card);card.setPadding(dp(12),dp(12),dp(12),dp(12));
                    LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,-2);lp.setMargins(0,dp(8),0,0);deviceCards.addView(card,lp);
                    card.addView(text(id.equals(current)?getString(R.string.device_current,label):label,16,TEXT));
                    if(item.optBoolean("available")){
                        long free=item.optLong("free",0),capacity=item.optLong("capacity",0);
                        card.addView(text(getString(R.string.device_space,android.text.format.Formatter.formatFileSize(this,Math.max(0,free)),android.text.format.Formatter.formatFileSize(this,Math.max(0,capacity))),14,MUTED));
                        if(!id.equals(current))card.addView(button(getString(R.string.storage_pick),ACCENT,()->{
                            if(!ip.equals(consoleIp.getText().toString().trim())||!secret.equals(key.getText().toString().trim())){status.setText(R.string.connection_changed);return;}
                            confirmQueueCommand("storedevice/"+id,getString(R.string.device_change,label),getString(R.string.device_change_note));
                        }));
                    }else card.addView(text(getString(R.string.storage_not_ready),13,MUTED));
                }
                status.setText(success?getString(R.string.device_results):getString(R.string.device_failure));
            });
        });
    }
    private void loadStore(int requested){
        if(busy)return;
        String ip=consoleIp.getText().toString().trim(),secret=key.getText().toString().trim();
        if(!RemoteProtocol.privateIp(ip)||!RemoteProtocol.validKey(secret)){status.setText(R.string.check_address);return;}
        if(requested<0)return;
        final String query=storeQuery.getText().toString().trim();
        final int offset=query.equals(storeActiveQuery)?requested:0;
        if(query.getBytes(java.nio.charset.StandardCharsets.UTF_8).length>64){status.setText(R.string.query_too_long);return;}
        final long generation=sessionGeneration;
        busy=true;status.setText(R.string.loading_store);
        worker.execute(()->{
            org.json.JSONArray rows=new org.json.JSONArray();int next=-1;boolean ok=false;
            try{
                org.json.JSONObject page=new org.json.JSONObject(RemoteProtocol.store(ip,secret,offset,query));
                if(page.optInt("schema")!=1)throw new java.io.IOException("Versão incompatível");
                rows=page.getJSONArray("items");if(rows.length()>16)throw new java.io.IOException("Página inválida");
                if(!page.isNull("next")){next=page.getInt("next");if(next<=offset||next>999999)throw new java.io.IOException("Cursor inválido");}
                ok=true;
            }catch(Exception e){}
            final org.json.JSONArray data=rows;final int cursor=next;final boolean success=ok;
            runOnUiThread(()->{
                if(!finishRequest(generation))return;
                if(!success){status.setText(R.string.store_unavailable);return;}
                storeCards.removeAllViews();
                storePages.received(offset,cursor);
                storeActiveQuery=query;
                storePager.show(storePages.number(),cursor>=0);
                storeResult.setText(data.length()==0?getString(cursor<0?R.string.no_matches:R.string.more_matches):
                    getString(R.string.page_items,data.length()));
                revealResults(storeResult);
                for(int i=0;i<data.length();i++){
                    org.json.JSONObject item=data.optJSONObject(i);if(item==null)continue;
                    final String id=item.optString("id"),name=item.optString("name");
                    LinearLayout card=new LinearLayout(this);card.setOrientation(LinearLayout.VERTICAL);NativeUi.separated(this,card);card.setPadding(dp(12),dp(12),dp(12),dp(12));
                    LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,-2);lp.setMargins(0,dp(8),0,0);storeCards.addView(card,lp);
                    TextView title=text(name,18,TEXT);title.setTypeface(null,Typeface.BOLD);card.addView(title);
                    card.addView(text(item.optString("category")+" • "+item.optString("version")+" • "+android.text.format.Formatter.formatFileSize(this,Math.max(0,item.optLong("bytes"))),14,MUTED));
                    if(item.optBoolean("queued"))card.addView(text(getString(R.string.in_queue),14,ACCENT));
                    if(item.optBoolean("install_review")&&id.matches("[1-9][0-9]{0,19}")){
                        card.addView(text(getString(R.string.package_local),14,ACCENT));
                        card.addView(button(getString(R.string.package_review),ACCENT,()->{
                            if(!ip.equals(consoleIp.getText().toString().trim())||!secret.equals(key.getText().toString().trim())){status.setText(R.string.connection_changed);return;}
                            confirmQueueCommand("storeinstall/"+id,getString(R.string.review_install,name),getString(R.string.review_note));
                        }));
                    }else if(item.optBoolean("package")&&id.matches("[1-9][0-9]{0,19}")){
                        card.addView(button(getString(R.string.queue_direct),ACCENT,()->confirmStore(ip,secret,id,name,true)));
                        if(!item.optBoolean("queued"))card.addView(button(getString(R.string.queue_add),PANEL,()->confirmStore(ip,secret,id,name,false)));
                    }else card.addView(text(getString(R.string.package_incompatible),13,MUTED));
                }
                status.setText(cursor<0?R.string.end_results:R.string.page_received);
            });
        });
    }
    private void confirmStore(String ip,String secret,String id,String name,boolean now){
        if(busy)return;
        if(!consoleIp.getText().toString().trim().equals(ip)||!key.getText().toString().trim().equals(secret)){status.setText(R.string.connection_changed);return;}
        new MaterialAlertDialogBuilder(this).setTitle(now?getString(R.string.queue_add_now):getString(R.string.queue_add_later))
            .setMessage(getString(R.string.download_note,name))
            .setNegativeButton(getString(R.string.cancel),null).setPositiveButton(now?getString(R.string.download_action):getString(R.string.queue_add_action),(d,w)->{
                if(consoleIp.getText().toString().trim().equals(ip)&&key.getText().toString().trim().equals(secret))
                    send((now?"storedownload/":"storequeue/")+id);
            }).show();
    }
    private void confirmQueueCommand(String command,String title,String description){
        if(busy)return;
        final String ip=consoleIp.getText().toString().trim(),secret=key.getText().toString().trim();
        if(!RemoteProtocol.privateIp(ip)||!RemoteProtocol.validKey(secret)){status.setText(R.string.check_address);return;}
        new MaterialAlertDialogBuilder(this).setTitle(title).setMessage(description).setNegativeButton(getString(R.string.cancel),null)
            .setPositiveButton(getString(R.string.queue_confirm),(d,w)->{if(ip.equals(consoleIp.getText().toString().trim())&&secret.equals(key.getText().toString().trim()))send(command);}).show();
    }
    private void renderDownloadCards(org.json.JSONArray rows,String ip,String secret){
        downloadCards.removeAllViews();
        for(int i=0;i<rows.length();i++){
            org.json.JSONObject row=rows.optJSONObject(i);if(row==null)continue;
            final String id=row.optString("id"),name=row.optString("name");
            if(!id.matches("[1-9][0-9]{0,19}"))continue;
            LinearLayout card=new LinearLayout(this);card.setOrientation(LinearLayout.VERTICAL);NativeUi.separated(this,card);card.setPadding(dp(12),dp(12),dp(12),dp(12));
            LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,-2);lp.setMargins(0,dp(8),0,0);downloadCards.addView(card,lp);
            card.addView(text((downloadOffset+i+1)+". "+name,16,TEXT));
            long total=row.optLong("total"),done=row.optLong("received");
            String state=row.optString("state");
            int label;
            switch(state){
                case "native_paused": label=R.string.partial_saved;break;
                case "native_verified": case "verified": label=R.string.download_verified;break;
                case "receiving": label=R.string.last_progress;break;
                case "failed": label=R.string.download_failed;break;
                default: label=R.string.no_progress;
            }
            card.addView(text(getString(label)+" · "+android.text.format.Formatter.formatFileSize(this,done)
                +" / "+android.text.format.Formatter.formatFileSize(this,total),14,MUTED));
            ProgressBar progress=new ProgressBar(this,null,android.R.attr.progressBarStyleHorizontal);progress.setMax(100);progress.setProgress(total>0?(int)Math.min(100,100.0*Math.max(0,done)/total):0);card.addView(progress);
            card.addView(button(getString(R.string.queue_priority),ACCENT,()->{
                if(!ip.equals(consoleIp.getText().toString().trim())||!secret.equals(key.getText().toString().trim())){status.setText(R.string.connection_changed);return;}
                confirmQueueCommand("storepriority/"+id,getString(R.string.priority_item,name),getString(R.string.priority_note));
            }));
            card.addView(button(getString(R.string.queue_remove),PANEL,()->{
                if(!ip.equals(consoleIp.getText().toString().trim())||!secret.equals(key.getText().toString().trim())){status.setText(R.string.connection_changed);return;}
                confirmQueueCommand("storeremove/"+id,getString(R.string.remove_item,name),getString(R.string.remove_note));
            }));
        }
    }
    private void refreshDownloads(){
        loadDownloads(downloadOffset,false);
    }
    private void loadDownloads(int requested,boolean navigate){
        if(busy||requested<0)return;
        String ip=consoleIp.getText().toString().trim(),secret=key.getText().toString().trim();
        if(!RemoteProtocol.privateIp(ip)||!RemoteProtocol.validKey(secret)){status.setText(R.string.check_address);return;}
        final long generation=sessionGeneration;
        busy=true;status.setText(R.string.loading_queue);
        worker.execute(()->{
            try{
                org.json.JSONObject obj=new org.json.JSONObject(RemoteProtocol.downloads(ip,secret,requested));
                if(obj.optInt("schema")!=1)throw new java.io.IOException("Versão incompatível");
                org.json.JSONArray rows=obj.getJSONArray("items");
                int total=obj.getInt("queue_total");
                boolean legacy=!obj.has("offset")&&!obj.has("next");
                int offset=legacy?0:obj.getInt("offset");
                int next=obj.isNull("next")?-1:obj.getInt("next");
                if(!RemoteProtocol.validDownloadPage(requested,offset,rows.length(),total,next,legacy))
                    throw new java.io.IOException("Fila inválida");
                for(int i=0;i<rows.length();i++){
                    org.json.JSONObject item=rows.getJSONObject(i);
                    long received=item.getLong("received");
                    if(received<0||received>item.getLong("total"))throw new java.io.IOException("Progresso inválido");
                }
                StringBuilder out=new StringBuilder(getString(R.string.transfer_status,obj.getBoolean("local_paused")?getString(R.string.transfer_paused):obj.getBoolean("local_active")?getString(R.string.transfer_active):getString(R.string.transfer_idle)));
                out.append("\n").append(size(obj,"local_done")).append(" / ").append(size(obj,"local_total"));
                if(obj.has("active_name"))out.append("\n\n").append(getString(R.string.download_live,obj.optString("active_name"))).append("\n").append(size(obj,"active_done")).append(" / ").append(size(obj,"active_total"));
                out.append("\n\n").append(getString(R.string.downloads));
                if(!legacy)out.append(" · ").append(obj.optString("storage").toUpperCase(java.util.Locale.ROOT));
                out.append("\n");
                if(!obj.getBoolean("queue_valid"))out.append(getString(R.string.queue_invalid));
                else if(total==0)out.append(getString(R.string.queue_empty));
                else out.append(getString(R.string.queue_range,offset+1,offset+rows.length(),total));
                if(legacy&&total>rows.length())out.append("\n").append(getString(R.string.legacy_limit));
                StringBuilder recent=new StringBuilder();
                org.json.JSONArray history=obj.optJSONArray("history");
                if(history!=null&&history.length()>0&&history.length()<=16){
                    recent.append(getString(R.string.recent_results));
                    for(int i=0;i<history.length();i++){
                        org.json.JSONObject entry=history.getJSONObject(i);
                        recent.append("\n").append(entry.getBoolean("success")?"✓ ":"• ").append(entry.getString("name"));
                        if(!entry.getBoolean("success"))recent.append(" · ").append(getString("paused".equals(entry.optString("status"))?R.string.transfer_paused:R.string.interrupted));
                    }
                }
                runOnUiThread(()->{
                    if(!finishRequest(generation))return;
                    downloadOffset=offset;
                    downloadNext=next;
                    downloads.setText(out);
                    downloadHistory.setText(recent);
                    downloadPager.show(offset/RemoteProtocol.DOWNLOAD_PAGE+1,next>=0);
                    renderDownloadCards(rows,ip,secret);
                    if(navigate)revealResults(downloads);
                    status.setText(R.string.queue_received);
                });
            }catch(Exception e){
                runOnUiThread(()->{
                    if(!finishRequest(generation))return;
                    status.setText(R.string.queue_unavailable);
                });
            }
        });
    }
    private void discoverConsole(){
        if(busy)return;
        String local=phoneIp.getText().toString().trim(),secret=key.getText().toString().trim();
        if(!RemoteProtocol.privateIp(local)||!RemoteProtocol.validKey(secret)){status.setText(R.string.pair_before_search);return;}
        final long generation=sessionGeneration;
        busy=true;status.setText(R.string.finding_console);
        worker.execute(()->{
            java.util.ArrayList<String> found=new java.util.ArrayList<>();boolean ok=false;
            try{found=ConsoleDiscovery.find(local,secret);ok=true;}catch(Exception e){}
            final String[] choices=found.toArray(new String[0]);final boolean success=ok;
            runOnUiThread(()->{
                if(!finishRequest(generation))return;
                if(!phoneIp.getText().toString().trim().equals(local)||!key.getText().toString().trim().equals(secret)){status.setText(R.string.search_again);return;}
                if(choices.length==0){status.setText(success?getString(R.string.no_console_reply):getString(R.string.search_unavailable));return;}
                new MaterialAlertDialogBuilder(this).setTitle(getString(R.string.console_found)).setItems(choices,(d,w)->{
                    consoleIp.setText(choices[w]);getPreferences(MODE_PRIVATE).edit().putString("console_ip",choices[w]).apply();status.setText(R.string.address_chosen);
                }).setNegativeButton(getString(R.string.cancel),null).show();
            });
        });
    }
    private void refreshMonitor(){
        if(busy)return;
        String ip=consoleIp.getText().toString().trim(),secret=key.getText().toString().trim();
        if(!RemoteProtocol.privateIp(ip)||!RemoteProtocol.validKey(secret)){status.setText(R.string.check_address);return;}
        final long generation=sessionGeneration;
        busy=true;status.setText(R.string.loading_metrics);
        worker.execute(()->{String result;boolean ok;
            try{result=formatSnapshot(RemoteProtocol.snapshot(ip,secret));ok=true;}
            catch(Exception e){result=getString(R.string.monitor_error);ok=false;}
            final String message=result;final boolean success=ok;
            runOnUiThread(()->{if(!finishRequest(generation))return;monitor.setText(message);status.setText(success?getString(R.string.monitor_received):getString(R.string.monitor_failed));metricReady=success;metricHost=ip;metricKey=secret;updateHomeConsole();recordVerification(ip,secret,success);if(success&&sessionMatches(ip,secret)&&homeMetrics!=null)homeMetrics.setText(message);});
        });
    }
    private static final int EXPORT_PAIRING=301;
    private void findLocalIp(){
        java.util.ArrayList<String> addresses=new java.util.ArrayList<>();
        try{
            java.util.Enumeration<java.net.NetworkInterface> interfaces=java.net.NetworkInterface.getNetworkInterfaces();
            while(interfaces!=null&&interfaces.hasMoreElements()){
                java.net.NetworkInterface network=interfaces.nextElement();if(!network.isUp()||network.isLoopback())continue;
                java.util.Enumeration<java.net.InetAddress> ips=network.getInetAddresses();
                while(ips.hasMoreElements()){String address=ips.nextElement().getHostAddress();if(RemoteProtocol.privateIp(address)&&!addresses.contains(address))addresses.add(address);}
            }
        }catch(Exception e){status.setText(R.string.local_ip_error);return;}
        if(addresses.isEmpty()){status.setText(R.string.no_local_ip);return;}
        if(addresses.size()==1){phoneIp.setText(addresses.get(0));status.setText(R.string.local_ip_found);return;}
        String[] options=addresses.toArray(new String[0]);
        new MaterialAlertDialogBuilder(this).setTitle(getString(R.string.network_select)).setItems(options,(d,w)->phoneIp.setText(options[w])).show();
    }
    private void exportPairing(){
        if(!RemoteProtocol.privateIp(phoneIp.getText().toString().trim())||!RemoteProtocol.validKey(key.getText().toString().trim())){status.setText(R.string.pair_before_export);return;}
        new MaterialAlertDialogBuilder(this).setTitle(getString(R.string.export_question))
            .setMessage(getString(R.string.export_note))
            .setNegativeButton(getString(R.string.cancel),null).setPositiveButton(getString(R.string.export_button),(d,w)->{
                android.content.Intent intent=new android.content.Intent(android.content.Intent.ACTION_CREATE_DOCUMENT);
                intent.addCategory(android.content.Intent.CATEGORY_OPENABLE);intent.setType("text/plain");intent.putExtra(android.content.Intent.EXTRA_TITLE,"cloud360-remote.txt");
                try{startActivityForResult(intent,EXPORT_PAIRING);}catch(Exception e){status.setText(R.string.file_picker_missing);}
            }).show();
    }
    @Override protected void onActivityResult(int request,int result,android.content.Intent data){
        super.onActivityResult(request,result,data);
        if(request!=EXPORT_PAIRING||result!=RESULT_OK||data==null||data.getData()==null)return;
        String phone=phoneIp.getText().toString().trim(),secret=key.getText().toString().trim();
        if(!RemoteProtocol.privateIp(phone)||!RemoteProtocol.validKey(secret)){status.setText(R.string.export_again);return;}
        try(java.io.OutputStream out=getContentResolver().openOutputStream(data.getData(),"wt")){
            if(out==null)throw new java.io.IOException("Arquivo indisponível");
            out.write((phone+"\n"+secret+"\n").getBytes(java.nio.charset.StandardCharsets.UTF_8));status.setText(R.string.pair_exported);
        }catch(Exception e){status.setText(R.string.pair_save_error);}
    }
    private void copyConfig(){
        String phone=phoneIp.getText().toString().trim(),secret=key.getText().toString().trim();
        if(!RemoteProtocol.privateIp(phone)||!RemoteProtocol.validKey(secret)){status.setText(R.string.check_phone_key);return;}
        ClipData clip=ClipData.newPlainText("Configuração IPTV",phone+"\n"+secret+"\n");
        if(Build.VERSION.SDK_INT>=24){android.os.PersistableBundle extras=new android.os.PersistableBundle();extras.putBoolean("android.content.extra.IS_SENSITIVE",true);clip.getDescription().setExtras(extras);}
        ((ClipboardManager)getSystemService(Context.CLIPBOARD_SERVICE)).setPrimaryClip(clip);
        status.setText(R.string.pair_copied);
    }
    private void send(String command){
        if(busy)return;
        String ip=consoleIp.getText().toString().trim(),secret=key.getText().toString().trim();
        if(!RemoteProtocol.privateIp(ip)||(command!=null&&!RemoteProtocol.validKey(secret))){status.setText(R.string.check_private_ip);return;}
        getPreferences(MODE_PRIVATE).edit().putString("console_ip",ip).apply();
        final long generation=sessionGeneration;
        busy=true;status.setText(R.string.contacting_xbox);
        worker.execute(()->{
            int response;
            try{response=RemoteProtocol.request(ip,secret,command);}
            catch(Exception e){response=-1;}
            final int code=response;
            runOnUiThread(()->{
                if(!finishRequest(generation))return;
                if("status".equals(command))recordVerification(ip,secret,code==200);
                if(code==200&&command!=null&&command.startsWith("storedevice/"))clearStore();
                status.setText(commandMessage(command,code));
            });
        });
    }
    private String commandMessage(String command,int code){
        if(code<0)return getString(R.string.console_unavailable);
        if(code!=200)return getString(R.string.command_denied,code);
        if(command==null)return getString(R.string.server_online);
        if(command.equals("status"))return getString(R.string.pair_verified);
        if(command.startsWith("storedownload/"))return getString(R.string.download_requested);
        if(command.startsWith("storequeue/"))return getString(R.string.queue_added);
        if(command.equals("storestart"))return getString(R.string.queue_started);
        if(command.equals("storepause"))return getString(R.string.queue_paused);
        if(command.startsWith("storeremove/"))return getString(R.string.queue_removed);
        if(command.startsWith("storepriority/"))return getString(R.string.queue_prioritized);
        if(command.startsWith("storeinstall/"))return getString(R.string.install_review);
        if(command.startsWith("storedevice/"))return getString(R.string.destination_changed);
        return getString(R.string.command_success);
    }
    @Override protected void onResume(){super.onResume();foreground=true;updateDownloadPolling();}
    @Override protected void onPause(){foreground=false;pollHandler.removeCallbacks(downloadPoll);super.onPause();}
    @Override protected void onDestroy(){pollHandler.removeCallbacks(downloadPoll);worker.shutdownNow();super.onDestroy();}
}
