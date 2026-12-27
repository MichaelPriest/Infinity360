const games = [
  ['Forza Horizon','Corrida · 2012','#ff8533','#441714',true],['Halo 3','Ação · 2007','#426d48','#101d16',true],
  ['Gears of War 3','Ação · 2011','#c59d57','#2f2116',true],['Red Dead Redemption','Aventura · 2010','#b12621','#35100e',true],
  ['Skate 3','Esporte · 2010','#e4d3a5','#46748a',false],['Minecraft','Sandbox · 2012','#65a84b','#254a20',false],
  ['Fable II','RPG · 2008','#54798c','#14242d',false],['Alan Wake','Suspense · 2010','#64737c','#171c20',true],
  ['Portal 2','Puzzle · 2011','#dbe0d8','#727e83',false],['Mass Effect 2','RPG · 2010','#387293','#101d2e',false],
  ['Assassin’s Creed II','Aventura · 2009','#d7dad4','#474b48',false],['Burnout Paradise','Corrida · 2008','#e76824','#3a1710',false]
  ,['Geometry Wars 2','Arcade · 2008','#ec4af0','#241044',true],['Trials Evolution','Arcade · 2012','#f08728','#33200f',false],
  ['Kinect Sports','Kinect · 2010','#64bfe5','#173b55',false],['Dance Central 3','Kinect · 2012','#ec4c87','#4c1230',false],
  ['XeXMenu','Homebrew · Utilitário','#63df8c','#143b28',true],['RetroArch 360','Homebrew · Emulador','#6f70df','#202153',false],
  ['Media Center','Aplicativo · Mídia','#42c9c4','#103b3a',false],['File Manager','Aplicativo · Sistema','#d4a944','#49350f',false]
].map((g,i)=>({name:g[0],meta:g[1],colors:[g[2],g[3]],favorite:g[4],played:20-i,size:Math.max(.2,4+(i*1.7)),installed:i!==10,platform:i<12?'xbox360':i<14?'arcade':i<16?'kinect':i<18?'homebrew':'apps'}));

// A private window or a full quota must not prevent the dashboard from starting.
function readLocal(key) {
  try { return localStorage.getItem(key); } catch { return null; }
}
function writeLocal(key, value) {
  try {
    if (value == null) localStorage.removeItem(key);
    else localStorage.setItem(key, value);
    return true;
  } catch {
    toast('Não foi possível salvar. Confira o espaço e as permissões do navegador.');
    return false;
  }
}
function imageSource(value) {
  if (typeof value !== 'string') return '';
  if (/^data:image\/(?:png|jpeg|webp);base64,[a-z0-9+/]+=*$/i.test(value)) return value;
  try {
    const url = new URL(value);
    if (['http:', 'https:'].includes(url.protocol) && !url.username && !url.password) return url.href;
  } catch { /* An empty or incomplete URL uses the default artwork. */ }
  return '';
}
function coverSource(game) {
  return imageSource(readLocal('cover-' + game.name)) || (artwork[game.name] ? 'art/' + artwork[game.name] + '.jpg' : '');
}
function addArtwork(container, src) {
  if (!src) return;
  const img = new Image();
  img.alt = '';
  img.referrerPolicy = 'no-referrer';
  img.addEventListener('error', () => img.remove(), {once:true});
  img.src = src;
  container.prepend(img);
}

function savedNames(key, defaults) {
  try {
    const value = JSON.parse(readLocal(key));
    if (Array.isArray(value)) return [...new Set(value.filter(name => games.some(game => game.name === name)))];
  } catch { /* Legacy or damaged storage: use the demo's initial collection. */ }
  return defaults;
}
const favorites = savedNames('aurorax-favorites', games.filter(g => g.favorite).map(g => g.name));
games.forEach(game => { game.favorite = favorites.includes(game.name); });
let recentNames = savedNames('aurorax-recents', games.slice(0, 6).map(g => g.name));
const artwork = {'Forza Horizon':'racing', 'Halo 3':'scifi', 'Gears of War 3':'action'};
let detailIndex = -1;
let detailOrigin = null;

function drawShelf(id, entries, empty) {
  const shelf = document.getElementById(id);
  shelf.replaceChildren();
  if (!entries.length) {
    const message = document.createElement('p');
    message.className = 'shelf-empty';
    message.textContent = empty;
    shelf.append(message);
    return;
  }
  for (const game of entries.slice(0, 3)) {
    const button = document.createElement('button');
    button.className = 'shelf-item';
    button.dataset.game = games.indexOf(game);
    const art = document.createElement('span');
    art.className = 'shelf-cover';
    art.style.backgroundImage = 'linear-gradient(145deg,' + game.colors.join(',') + ')';
    addArtwork(art, coverSource(game));
    const title = document.createElement('strong');
    title.textContent = game.name;
    button.append(art, title);
    shelf.append(button);
  }
}

function drawHome() {
  document.querySelector('#profileGameCount').textContent=games.length;
  drawShelf('recentShelf', recentNames.map(name => games.find(game => game.name === name)), 'Os jogos abertos aparecem aqui.');
  drawShelf('favoriteShelf', games.filter(g => g.favorite), 'Use X em um jogo para favoritar.');
}
document.querySelector('.home-shelves').addEventListener('click', event => {
  const card = event.target.closest('[data-game]');
  if (card) openGame(Number(card.dataset.game));
});
let activeFilter = 'all';
let activePlatform = 'all';

const generic = {
  apps:{kicker:'APLICATIVOS',title:'Homebrew & utilitários',text:'Inicie e gerencie ferramentas instaladas.',tabs:['Instalados','Serviços','Atualizações']},
  emulators:{kicker:'EMULADORES',title:'Coleção retrô',text:'ROMs, saves e controles organizados por sistema.',tabs:['Sistemas','ROMs recentes','Configurar']},
  files:{kicker:'ARQUIVOS',title:'Gerenciador de arquivos',text:'Copie e organize HDD, USB e compartilhamentos.',tabs:['HDD1:','USB0:','Rede']},
  system:{kicker:'SISTEMA',title:'Status do console',text:'Monitore hardware, rede, armazenamento e serviços.',tabs:['Visão geral','Armazenamento','Rede','Energia']}
};

const views=document.querySelectorAll('.view');
function show(id){views.forEach(v=>v.classList.remove('active'));const direct=document.querySelector(`#${id}.view`);if(direct)direct.classList.add('active');else{renderModule(id);document.querySelector('#generic').classList.add('active')}window.scrollTo(0,0)}
document.querySelectorAll('[data-view]').forEach(b=>b.addEventListener('click',()=>show(b.dataset.view)));
document.querySelectorAll('[data-library]').forEach(button => button.onclick = () => {
  activePlatform = 'all';
  document.querySelector('#search').value = '';
  show('games');
  document.querySelector(`[data-filter="${button.dataset.library}"]`).click();
});

let currentModule='apps';
function renderModule(id,tab=0){currentModule=id;const d=generic[id];document.querySelector('#genericKicker').textContent=d.kicker;document.querySelector('#genericTitle').textContent=d.title;document.querySelector('#genericText').textContent=d.text;document.querySelector('#moduleNav').innerHTML=d.tabs.map((x,i)=>`<button class="${i===tab?'selected':''}" data-module-tab="${i}">${x}</button>`).join('');document.querySelectorAll('[data-module-tab]').forEach(b=>b.onclick=()=>renderModule(id,+b.dataset.moduleTab));document.querySelector('#moduleActions').innerHTML=moduleActions(id);document.querySelector('#moduleContent').innerHTML=moduleContent(id,tab);wireModuleActions()}
function moduleActions(id){if(id==='files')return '<button data-action="open-device">▱ ABRIR PASTA LOCAL</button><button data-action="new-folder">＋ PASTA</button><button data-action="paste">COLAR</button>';if(id==='system')return '<button data-action="refresh-system">↻ ATUALIZAR</button>';if(id==='emulators')return '<button data-action="scan-roms">↻ ESCANEAR ROMS</button>';return '<button data-action="refresh-apps">↻ ATUALIZAR</button>'}
const appItems=[['Aurora Updater','Atualizações','2.1.0'],['FTP Server','Serviço','Ativo'],['Media Player','Mídia','1.8.2'],['File Manager','Sistema','3.0.1'],['Screenshot Tool','Utilitário','1.2.0'],['DashLaunch','Sistema','3.21']];
const fileItems={0:[['Content','Pasta','—'],['Games','Pasta','—'],['INFINITY 360','Pasta','—'],['launch.ini','Arquivo','4 KB'],['system.log','Arquivo','28 KB']],1:[['Games','Pasta','—'],['ROMs','Pasta','—'],['Covers','Pasta','—']],2:[['MEDIA-SERVER','SMB','Online'],['PC-GAMING','FTP','Online']]};
function moduleContent(id,tab){
 if(id==='apps')return `<div class="data-list">${appItems.filter((_,i)=>tab!==2||i===0).map((x,i)=>`<button data-launch="${x[0]}"><span class="list-icon">${i%2?'⚙':'⌘'}</span><span><b>${x[0]}</b><small>${x[1]}</small></span><i>${x[2]}　▶</i></button>`).join('')}</div>`;
 if(id==='emulators'){const systems=[['Super Nintendo','184 ROMs','◈'],['Mega Drive','126 ROMs','◆'],['Nintendo 64','42 ROMs','●'],['PlayStation','37 ROMs','▣'],['Arcade','312 ROMs','✦'],['Game Boy Advance','98 ROMs','▤']];return `<div class="system-grid">${systems.map(x=>`<button data-system="${x[0]}"><b>${x[2]}</b><strong>${x[0]}</strong><small>${x[1]}</small></button>`).join('')}</div>`}
 if(id==='files')return `<div class="file-toolbar"><span>Dispositivo / ${generic.files.tabs[tab]}</span><span>${tab===0?'102 GB livres':tab===1?'48 GB livres':'2 conexões'}</span></div><div class="data-list files-list">${fileItems[tab].map(x=>`<button data-file="${x[0]}"><span class="list-icon">${x[1]==='Pasta'?'▰':'▱'}</span><span><b>${x[0]}</b><small>${x[1]}</small></span><i>${x[2]}</i></button>`).join('')}</div>`;
 const panels=tab===0?[['CPU','52 °C','Normal'],['GPU','55 °C','Normal'],['MEMÓRIA','61%','Disponível: 198 MB'],['VENTOINHA','65%','Automático']]:tab===1?[['HDD1','218 / 320 GB','68% utilizado'],['USB0','16 / 64 GB','Montado'],['CACHE','1.2 GB','Limpar']]:tab===2?[['ENDEREÇO IP','192.168.1.36','Conectado'],['FTP','Porta 21','Ativo'],['LINK','100 Mbps','Cabo']]:[['TEMPO LIGADO','2h 14m','Sessão atual'],['VENTOINHA','65%','Automático'],['INICIALIZAÇÃO','INFINITY 360','Padrão']];return `<div class="metrics-grid">${panels.map(x=>`<article><small>${x[0]}</small><b>${x[1]}</b><span>${x[2]}</span></article>`).join('')}</div>${tab===3?'<label class="fan-control">Ventoinha manual <input id="fanRange" type="range" min="40" max="100" value="65"><output>65%</output></label>':''}`
}
async function openLocalDirectory() {
  if (!window.showDirectoryPicker) return toast('Este navegador não oferece acesso a pastas locais.');
  try {
    const handle = await window.showDirectoryPicker({mode:'read'});
    const listing = document.createElement('div');
    listing.className = 'data-list files-list';
    for await (const [name, entry] of handle.entries()) {
      const row = document.createElement('button');
      row.dataset.file = name;
      row.innerHTML = '<span class="list-icon"></span><span><b></b><small></small></span>';
      row.querySelector('b').textContent = name;
      row.querySelector('small').textContent = entry.kind === 'directory' ? 'Pasta' : 'Arquivo';
      row.querySelector('.list-icon').textContent = entry.kind === 'directory' ? '▰' : '▱';
      listing.append(row);
    }
    const header = document.createElement('div');
    header.className = 'file-toolbar';
    header.textContent = handle.name + ' · ' + listing.childElementCount + ' itens';
    if (currentModule === 'files') {
      document.querySelector('#moduleContent').replaceChildren(header, listing);
      wireModuleActions();
    }
  } catch (error) {
    if (error.name !== 'AbortError') toast('Não foi possível abrir a pasta.');
  }
}
function wireModuleActions(){document.querySelectorAll('[data-launch]').forEach(b=>b.onclick=()=>toast(`Iniciando ${b.dataset.launch}…`));document.querySelectorAll('[data-system]').forEach(b=>b.onclick=()=>toast(`${b.dataset.system}: biblioteca aberta`));document.querySelectorAll('[data-file]').forEach(b=>b.onclick=()=>toast(b.dataset.file + ' · Prévia de leitura'));document.querySelectorAll('[data-action]').forEach(b=>b.onclick=()=>{if(b.dataset.action==='open-device')return openLocalDirectory();toast({"new-folder":'Nova pasta criada no dispositivo virtual',paste:'Item colado','refresh-system':'Sensores atualizados','scan-roms':'Varredura concluída: 799 ROMs','refresh-apps':'Aplicativos atualizados'}[b.dataset.action])});const fan=document.querySelector('#fanRange');if(fan)fan.oninput=()=>{fan.nextElementSibling.value=fan.value+'%'}}

function searchKey(text) {
  return text.normalize('NFD').replace(/[\u0300-\u036f]/g,'').toLocaleLowerCase('pt-BR').replace(/’/g,"'");
}
const gameKeys = games.map(g => searchKey([g.name,g.meta,g.platform].join(' ')));
const platformNames = {xbox360:'Xbox 360', homebrew:'Homebrew', arcade:'Arcade', kinect:'Kinect', apps:'App'};
function gameCard(game) {
  const index = games.indexOf(game);
  const card = document.createElement('button');
  card.className = 'game-card focusable';
  card.dataset.game = index;
  card.innerHTML = '<span class="cover"><strong></strong><span class="cover-edit" title="Editar capa">✎</span></span><strong></strong><small></small>';
  const cover = card.firstElementChild;
  cover.style.setProperty('--start',game.colors[0]);
  cover.style.setProperty('--end',game.colors[1]);
  cover.style.setProperty('--angle', (index * 47 % 180) + 'deg');
  cover.dataset.kind = platformNames[game.platform];
  cover.querySelector('strong').textContent=game.name;
  cover.querySelector('.cover-edit').dataset.cover=index;
  addArtwork(cover, coverSource(game));
  card.querySelector(':scope > strong').textContent=(game.favorite?'♥  ':'')+game.name;
  card.querySelector('small').textContent=game.meta + ' · ' + (game.installed?game.size.toFixed(1).replace('.',',')+' GB':'Não instalado');
  card.setAttribute('aria-label',game.name+(game.favorite?', favorito':'')+(game.installed?'':', não instalado'));
  return card;
}
function render(filter=activeFilter) {
  activeFilter=filter;
  const terms=searchKey(document.querySelector('#search').value).split(/\s+/).filter(Boolean);
  const matches=games.filter((g,i)=>(activePlatform==='all'||g.platform===activePlatform)
    && terms.every(word => gameKeys[i].includes(word)));
  const list=matches.filter(g => (filter!=='favorite'||g.favorite)
    && (filter!=='recent'||recentNames.includes(g.name)) && (filter!=='installed'||g.installed));
  const sort=document.querySelector('#sort').value;
  if(filter==='recent')list.sort((a,b)=>recentNames.indexOf(a.name)-recentNames.indexOf(b.name));
  else if(sort==='played')list.sort((a,b)=>b.played-a.played);
  else if(sort==='size')list.sort((a,b)=>b.size-a.size);
  else list.sort((a,b)=>a.name.localeCompare(b.name,'pt-BR'));
  document.querySelector('#sort').disabled=filter==='recent';
  document.querySelector('#allCount').textContent=matches.length;
  document.querySelector('#favoriteCount').textContent=matches.filter(g=>g.favorite).length;
  const installed=list.filter(game=>game.installed);
  const size=installed.reduce((total,game)=>total+game.size,0);
  document.querySelector('#libraryCount').textContent=list.length+(list.length===1?' título':' títulos')
    +'  ·  '+size.toFixed(1).replace('.',',')+' GB instalados';
  document.querySelector('#resetLibrary').hidden=!(terms.length||activePlatform!=='all'||filter!=='all');
  const grid=document.querySelector('#gameGrid');
  grid.replaceChildren(...list.map(gameCard));
  if(!list.length) {
    const empty=document.createElement('p');
    empty.className='library-empty';
    empty.textContent='Nenhum título encontrado. Tente outro termo ou limpe os filtros.';
    grid.append(empty);
  }
  document.querySelectorAll('[data-filter],.platform-tabs [data-platform]').forEach(b=>{
    const selected=b.dataset.filter===filter || b.dataset.platform===activePlatform;
    b.classList.toggle('selected',selected);
    b.setAttribute('aria-pressed',String(selected));
  });
}
document.querySelector('#gameGrid').onclick=event=>{
  const card=event.target.closest('[data-game]');
  if (!card) return;
  if (event.target.closest('[data-cover]')) openCover(Number(card.dataset.game));
  else openGame(Number(card.dataset.game));
};
document.querySelector('#resetLibrary').onclick=()=>{
  document.querySelector('#search').value='';
  activePlatform='all';
  render('all');
  document.querySelector('#search').focus();
};
document.querySelectorAll('.platform-tabs [data-platform]').forEach(b=>b.onclick=()=>{activePlatform=b.dataset.platform;render()});
function persist(){
  drawHome();
  return writeLocal('aurorax-favorites',JSON.stringify(games.filter(g=>g.favorite).map(g=>g.name)));
}
function openGame(index) {
  const game = games[index];
  const modal = document.querySelector('#modal');
  if (!modal.classList.contains('open')) {
    const origin = document.activeElement;
    detailOrigin = {parent: origin.closest('.shelf, #gameGrid')?.id, index};
  }
  detailIndex = index;
  document.querySelector('#modalTitle').textContent = game.name;
  document.querySelector('#modalMeta').textContent = `${game.meta} · ${game.size.toFixed(1)} GB · ${game.installed ? 'Instalado em HDD1' : 'Disponível para instalar'}`;
  const cover=document.querySelector('#modalCover');
  cover.replaceChildren();
  cover.style.background='linear-gradient(145deg,'+game.colors.join(',')+')';
  addArtwork(cover,coverSource(game));
  document.querySelector('#favorite').textContent = game.favorite ? '♥ FAVORITO' : '♡ FAVORITO';
  document.querySelector('#playGame').disabled = !game.installed;
  modal.classList.add('open');
  modal.setAttribute('aria-hidden','false');
  (game.installed ? document.querySelector('#playGame') : document.querySelector('#favorite')).focus();
}
function closeDetails() {
  const modal = document.querySelector('#modal');
  modal.classList.remove('open');
  const parent = detailOrigin?.parent && document.getElementById(detailOrigin.parent);
  const focus = parent?.querySelector(`[data-game="${detailIndex}"]`) || parent?.querySelector('button') || document.querySelector('.view.active button');
  focus?.focus();
  modal.setAttribute('aria-hidden','true');
  detailIndex = -1;
}
document.querySelector('#favorite').onclick = () => {
  const game = games[detailIndex];
  if (!game) return;
  game.favorite = !game.favorite;
  persist();
  render();
  document.querySelector('#favorite').textContent = game.favorite ? '♥ FAVORITO' : '♡ FAVORITO';
};
document.querySelector('#playGame').onclick = () => {
  const game = games[detailIndex];
  if (!game?.installed) return;
  recentNames = [game.name, ...recentNames.filter(name => name !== game.name)];
  const saved=writeLocal('aurorax-recents', JSON.stringify(recentNames));
  drawHome();
  render();
  closeDetails();
  if(saved) toast('Execução simulada · ' + game.name);
};
document.querySelector('.modal-close').onclick = closeDetails;
document.querySelector('#search').oninput=()=>render();document.querySelector('#sort').onchange=()=>render();
document.querySelectorAll('[data-filter]').forEach(b=>b.onclick=()=>render(b.dataset.filter));
let toastTimer;
function toast(text){clearTimeout(toastTimer);const t=document.querySelector('#toast');t.textContent=text;t.classList.add('show');toastTimer=setTimeout(()=>t.classList.remove('show'),2200)}
document.addEventListener('click',e=>{const b=e.target.closest('[data-toast]');if(b)toast(b.dataset.toast)});
const guide=document.querySelector('#guide');
let guideOrigin, panelOrigin;
function toggleGuide(force) {
  const open=force??!guide.classList.contains('open');
  if (open && !guide.classList.contains('open')) guideOrigin=document.activeElement;
  guide.classList.toggle('open',open);
  if(open)guide.setAttribute('aria-hidden','false');
  guide.inert=!open;
  if(open) document.querySelector('#closeGuide').focus();
  else {
    if(guideOrigin?.isConnected) guideOrigin.focus();
    guide.setAttribute('aria-hidden','true');
  }
}
function openPanel(id,origin=document.activeElement) {
  const panel=document.getElementById(id);
  panelOrigin=origin;
  panel.classList.add('open');
  panel.setAttribute('aria-hidden','false');
  panel.querySelector('button')?.focus();
}
function closePanel(panel) {
  if(panel.id==='settingsPanel') resetSettings();
  if(panel.id==='coverPanel') ++coverRevision;
  panel.classList.remove('open');
  if(panelOrigin?.isConnected && panelOrigin.getClientRects().length)panelOrigin.focus();
  else document.querySelector('.view.active button')?.focus();
  panel.setAttribute('aria-hidden','true');
}
document.querySelector('#closeGuide').onclick=()=>toggleGuide(false);
document.querySelectorAll('#guide [data-view]').forEach(b=>b.addEventListener('click',()=>toggleGuide(false)));
document.querySelector('[data-guide="downloads"]').onclick=()=>{
  toggleGuide(false);
  show('store');
  showDownloads(true);
  document.querySelector('#queueToggle').focus();
};
document.querySelector('[data-guide="network"]').onclick=()=>{
  toggleGuide(false);
  show('system');
  renderModule('system',2);
  document.querySelector('#moduleNav .selected')?.focus();
};
document.querySelector('[data-guide="power"]').onclick=()=>toast('Energia indisponível na prévia web.');
document.querySelector('#guide [data-guide="settings"]').onclick=()=>{toggleGuide(false);openPanel('settingsPanel')};
for(const id of ['settings','profile','cover']) {
  const panel=document.getElementById(id+'Panel');
  panel.querySelector('.'+id+'-close').onclick=()=>closePanel(panel);
}

const themes={aurora:['#78e819','#07100e','#101b17'],carbon:['#f0f2f1','#080a0a','#202322'],blades:['#f28c20','#161616','#3a2a1b'],ocean:['#35c8ef','#07131b','#12374a']};
const settingIds=['accent','profileName','reduceMotion','sound','weatherLocation','temperatureUnit','libraryLayout','language','coverServer','autoFtp','autoUpdate','confirmLaunch','parentalControl'];
const settingKey=id=>id==='profileName'?'profile':id;
const settings={theme:'aurora',avatar:''};
let savedSettings;
try { savedSettings=JSON.parse(readLocal('aurorax-settings')); } catch { /* Fall back to the form defaults. */ }
if (savedSettings && typeof savedSettings==='object') {
  // This preview does not enforce parental controls. Discard any legacy local PIN.
  if (Object.hasOwn(savedSettings, 'parentalPin')) {
    delete savedSettings.parentalPin;
    writeLocal('aurorax-settings', JSON.stringify(savedSettings));
  }
  if (typeof savedSettings.theme==='string' && Object.hasOwn(themes,savedSettings.theme)) settings.theme=savedSettings.theme;
  settings.avatar=imageSource(savedSettings.avatar);
}
for (const id of settingIds) {
  const el=document.getElementById(id);
  const key=settingKey(id);
  const saved=savedSettings?.[key];
  const initial=el.type==='checkbox'?el.checked:el.value;
  const valid=typeof saved===typeof initial
    && (el.tagName!=='SELECT'||Array.from(el.options).some(option=>option.value===saved))
    && (id!=='accent'||/^#[\da-f]{6}$/i.test(saved));
  settings[key]=valid?saved:initial;
}
let selectedTheme, draftAvatar, avatarRevision=0;
function applyTheme(name) {
  selectedTheme=name;
  const [accent,bg,panel]=themes[name];
  document.documentElement.style.setProperty('--green',accent);
  document.documentElement.style.setProperty('--theme-bg',bg);
  document.documentElement.style.setProperty('--theme-panel',panel);
  document.querySelectorAll('[data-theme]').forEach(b=>b.classList.toggle('selected',b.dataset.theme===name));
}
function updateAvatar(data) {
  const profile=settings.profile.trim()||'I360';
  document.querySelector('#profileTitle').textContent=profile;
  for(const id of ['avatarInitials','profileInitials']){
    const initials=document.getElementById(id);
    initials.textContent=profile.slice(0,2).toUpperCase();
    initials.hidden=Boolean(data);
  }
  for(const id of ['avatarImage','profileAvatarImage']){
    const image=document.getElementById(id);
    image.hidden=!data;
    if(data)image.src=data;
    else image.removeAttribute('src');
  }
}
function resetSettings() {
  ++avatarRevision;
  draftAvatar=settings.avatar;
  document.querySelector('#avatarFile').value='';
  for(const id of settingIds) {
    const el=document.getElementById(id);
    el[el.type==='checkbox'?'checked':'value']=settings[settingKey(id)];
  }
  applyTheme(settings.theme);
  document.documentElement.style.setProperty('--green',settings.accent);
  document.body.classList.toggle('reduce-motion',settings.reduceMotion);
  document.querySelector('#gameGrid').classList.toggle('compact',settings.libraryLayout==='compact');
  updateAvatar(settings.avatar);
}
resetSettings();
document.querySelectorAll('[data-theme]').forEach(b=>b.onclick=()=>{
  applyTheme(b.dataset.theme);
  document.querySelector('#accent').value=themes[selectedTheme][0];
});
document.querySelector('#accent').oninput=e=>document.documentElement.style.setProperty('--green',e.target.value);
function readImage(file,done) {
  if (!file) return;
  if (file.size>1024*1024) return toast('Imagem muito grande. O limite é 1 MB.');
  if (!['image/png','image/jpeg','image/webp'].includes(file.type))return toast('Selecione uma imagem PNG, JPEG ou WebP.');
  const reader=new FileReader();
  reader.onerror=()=>toast('Falha ao ler a imagem.');
  reader.onload=()=>{
    const image=new Image();
    image.onload=()=>done(reader.result);
    image.onerror=()=>toast('Não foi possível abrir esta imagem.');
    image.src=reader.result;
  };
  reader.readAsDataURL(file);
}
document.querySelector('#avatarFile').onchange=e=>{
  const revision=++avatarRevision;
  readImage(e.target.files[0],data=>{
    if(revision!==avatarRevision)return;
    draftAvatar=data;
    updateAvatar(data);
  });
};
document.querySelector('#avatarButton').onclick=()=>openPanel('profilePanel');
document.querySelector('#profilePanel [data-guide="settings"]').onclick=()=>{
  closePanel(document.querySelector('#profilePanel'));
  openPanel('settingsPanel');
};
document.querySelector('#saveSettings').onclick=()=>{
  const value={theme:selectedTheme,avatar:draftAvatar};
  for (const id of settingIds) {
    const el=document.getElementById(id);
    value[settingKey(id)]=el.type==='checkbox'?el.checked:el.value;
  }
  if(!writeLocal('aurorax-settings',JSON.stringify(value)))return;
  Object.assign(settings,value);
  updateWeather();
  closePanel(document.querySelector('#settingsPanel'));
  toast('Configurações salvas.');
};

let coverGame=-1,coverRevision=0,pendingCover='';
const coverUrl=document.querySelector('#coverUrl');
function previewCover(value) {
  pendingCover=imageSource(value);
  const preview=document.querySelector('#coverPreview');
  preview.replaceChildren();
  addArtwork(preview,pendingCover);
}
function openCover(index) {
  coverGame=index;
  ++coverRevision;
  const game=games[index];
  const saved=imageSource(readLocal('cover-'+game.name));
  document.querySelector('#coverGameTitle').textContent=game.name;
  document.querySelector('#coverFile').value='';
  coverUrl.value=saved.startsWith('http')?saved:'';
  previewCover(saved);
  openPanel('coverPanel');
}
document.querySelector('#editGameCover').onclick=()=>{
  const index=detailIndex;
  closeDetails();
  openCover(index);
};
document.querySelector('#coverFile').onchange=e=>{
  const revision=++coverRevision;
  readImage(e.target.files[0],data=>{
    if(revision!==coverRevision)return;
    coverUrl.value='';
    previewCover(data);
  });
};
coverUrl.oninput=()=>{
  ++coverRevision;
  document.querySelector('#coverFile').value='';
  previewCover(coverUrl.value);
};
function saveCover(value) {
  if(coverGame<0||!writeLocal('cover-'+games[coverGame].name,value))return;
  const parent=panelOrigin?.closest('.shelf, #gameGrid');
  closePanel(document.querySelector('#coverPanel'));
  drawHome();
  render();
  const cardSelector='[data-game="'+coverGame+'"]';
  (parent?.querySelector(cardSelector)||document.querySelector('.view.active '+cardSelector))?.focus();
  toast(value?'Capa salva no navegador.':'Capa restaurada.');
}
document.querySelector('#applyCover').onclick=()=>{
  if(!pendingCover)return toast('Escolha uma imagem ou informe uma URL HTTP ou HTTPS válida.');
  saveCover(pendingCover);
};
document.querySelector('#removeCover').onclick=()=>saveCover(null);
const storeItems=[['Tema Blades','Tema gratuito','Uma releitura leve da interface clássica','#6edb49'],['Pacote PT-BR','Tradução gratuita','Textos revisados para a dashboard','#31a7df'],['Capas essenciais','Capas autorizadas','Metadados e artes livres da biblioteca','#ef9034'],['OpenLara 360','Homebrew gratuito','Port comunitário de código aberto','#b365e7'],['Retro Pack','Configuração','Presets para emuladores, sem ROMs','#e74f66'],['Tema Carbon','Tema gratuito','Visual escuro de alto contraste','#748079']];
const queueOnly=document.querySelector('#queueToggle');
const queue=new Map();
const installedPackage=name=>readLocal('package-'+name)==='installed';
function showDownloads(only) {
  queueOnly.setAttribute('aria-pressed',String(only));
  queueOnly.textContent=only?'Ver catálogo':'Ver downloads';
  let visible=0;
  for(const button of document.querySelectorAll('[data-package]')){
    const name=button.dataset.package;
    const installed=installedPackage(name);
    const active=queue.get(name);
    const card=button.closest('.store-item');
    card.hidden=only&&!installed&&!active;
    if(!card.hidden)visible++;
    button.previousElementSibling.value=installed?100:active?.progress||0;
    button.textContent=installed?'✓ Instalado':!active?'Baixar':active.paused?'Retomar · '+active.progress+'%':'Pausar · '+active.progress+'%';
  }
  document.querySelector('#queueEmpty').hidden=visible>0;
  document.querySelector('#queueCount').textContent=queue.size;
}
document.querySelector('#storeGrid').innerHTML=storeItems.map((item,i)=>'<article class="store-item"><div style="--item:'+item[3]+'">'+(i%2?'◈':'✦')+'</div><p class="eyebrow">'+item[1]+'</p><h3>'+item[0]+'</h3><p>'+item[2]+'</p><progress value="0" max="100" aria-label="'+item[0]+'"></progress><button data-package="'+item[0]+'"></button></article>').join('');
const viewingQueue=()=>queueOnly.getAttribute('aria-pressed')==='true';
queueOnly.onclick=()=>showDownloads(!viewingQueue());
function downloadPackage(button){
  const name=button.dataset.package;
  if(installedPackage(name))return toast('Pacote já instalado nesta prévia.');
  if(queue.has(name)){
    const entry=queue.get(name);
    entry.paused=!entry.paused;
  }else{
    const entry={progress:0,paused:false};
    queue.set(name,entry);
    const timer=setInterval(()=>{
      if(entry.paused)return;
      entry.progress+=5;
      if(entry.progress>=100){
        clearInterval(timer);
        queue.delete(name);
        if(writeLocal('package-'+name,'installed'))toast(name+' instalado na prévia.');
      }
      showDownloads(viewingQueue());
    },220);
  }
  showDownloads(viewingQueue());
}
document.querySelectorAll('[data-package]').forEach(b=>b.onclick=()=>downloadPackage(b));
document.querySelector('#guide [data-view="store"]').addEventListener('click',()=>showDownloads(false));
showDownloads(false);
const climates={'São Paulo':[24,'☀','Ensolarado'],'Rio de Janeiro':[28,'☀','Céu limpo'],'Curitiba':[17,'☁','Nublado'],'Brasília':[26,'⛅','Parcialmente nublado'],'Lisboa':[20,'🌤','Agradável']};
function updateWeather(city=settings.weatherLocation||'São Paulo',unit=settings.temperatureUnit||'c'){const data=climates[city]||climates['São Paulo'];const temp=unit==='f'?Math.round(data[0]*9/5+32):data[0];const suffix=unit==='f'?'°F':'°';document.querySelector('#weatherCity').textContent=city;document.querySelector('#weatherTitle').textContent=city;document.querySelector('#weatherTemp').textContent=temp+suffix;document.querySelector('#weatherLarge').textContent=temp+suffix;document.querySelector('#weatherIcon').textContent=data[1];document.querySelector('#weatherCondition').textContent=data[2];document.querySelector('#forecast').innerHTML=['HOJE','AMANHÃ','SÁBADO','DOMINGO','SEGUNDA'].map((day,i)=>`<div><small>${day}</small><b>${i%2?'⛅':data[1]}</b><strong>${temp-i}${suffix}</strong></div>`).join('')}
updateWeather();

function updateClock(){const now=new Date();document.querySelector('#clock').textContent=now.toLocaleTimeString('pt-BR',{hour:'2-digit',minute:'2-digit'});document.querySelector('#guideTime').textContent=`Sessão ativa · ${now.toLocaleDateString('pt-BR')}`}
updateClock(); setInterval(updateClock,1000); drawHome(); render();
