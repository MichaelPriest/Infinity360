import { test } from "node:test";
import assert from "node:assert/strict";
import {catalogFilter, scheduleFor, parseM3U, attrsFromExtinf, inferType, streamFormat, parseXmltvDate, normalizeXtream, playableUrl} from "../catalog.mjs";
test("M3U carrega logos, ids, grupos e urls", () => {
 const sample = '#EXTM3U\n#EXTINF:-1 tvg-logo="https://images.example.org/logo.png" tvg-id="news.br" group-title="Notícias",Notícias\nhttps://video.example.org/stream.m3u8\n';
 const r = parseM3U(sample);
 assert.equal(r.entries.length, 1);
 assert.equal(r.entries[0].logo, "https://images.example.org/logo.png");
 assert.equal(r.entries[0].tvgId, "news.br");
 assert.equal(r.entries[0].group, "Notícias");
 assert.equal(streamFormat(r.entries[0].url), "HLS");
});
test("URLs perigosas são recusadas e repetidas não duplicam",()=>{
 const sample = '#EXTM3U\n#EXTINF:-1,OK\nhttps://example.org/a.m3u8\n#EXTINF:-1,Repeated\nhttps://example.org/a.m3u8\n#EXTINF:-1,Invalid\njavascript:alert(1)\n';
 const r=parseM3U(sample);
 assert.equal(r.entries.length,1); assert.equal(r.duplicates,1); assert.equal(r.invalid,1);
 assert.equal(playableUrl("javascript:alert(1)"),"");
});
test("classifica filme, série e live",()=>{
 assert.equal(inferType({kind:"series",group:""},),"series");
 assert.equal(inferType({group:"Filmes UHD",url:"x"}),"movies");
 assert.equal(inferType({group:"CANAIS: FILMES E SÉRIES",url:"https://example.org/channel.ts"}),"live");
 assert.equal(inferType({group:"Esportes",url:"https://example.org/tv.ts"}),"live");
});
test("data XMLTV usa fuso -0300",()=>{
 assert.equal(new Date(parseXmltvDate("20261105190000 -0300")).toISOString(),"2026-11-05T22:00:00.000Z");
});
test("Xtream normaliza com categorias e imagens",()=>{
 const list=normalizeXtream({server:"https://provider.example.org",username:"demo",password:"demo",categories:[{category_id:"7",category_name:"Documentários"}],channels:[{stream_id:42,name:"Natureza",category_id:"7",stream_icon:"https://example.org/logo.jpg"}]});
 assert.equal(list.length,1);assert.equal(list[0].group,"Documentários");
 assert.equal(list[0].logo,"https://example.org/logo.jpg");
 assert.equal(list[0].url,"https://provider.example.org/live/demo/demo/42.ts");
});

test("grupos de cinema do Nexus funcionam em URLs sem extensão",()=>{
 for(const group of ["Animes","Desenhos"]) {
  assert.equal(inferType({group,url:"https://example.org/catalogo/42"}),"movies");
 }
 assert.equal(inferType({group:"Canais de desenhos",url:"https://example.org/42"}),"live");
});

test("o título conserva vírgulas e apóstrofos após os atributos",()=>{
 const list = parseM3U(`#EXTM3U\n#EXTINF:-1 tvg-name="TV, A" group-title="Filmes",D'Água, Parte 2\nhttps://example.org/title\n`);
 assert.equal(list.entries[0].name,"D'Água, Parte 2");
 assert.equal(list.entries[0].tvgName,"TV, A");
 const previous = parseM3U("#EXTM3U\n#EXTINF:-1,Parte 2\nhttps://example.org/title");
 const withComma = parseM3U("#EXTM3U\n#EXTINF:-1,Férias, Parte 2\nhttps://example.org/title");
 assert.equal(withComma.entries[0].id,previous.entries[0].id);
});

test("busca combina título e grupo sem depender de acento ou posição", () => {
  const channel = {name:"São Miguel", group:"Notícias"};
  assert.ok(catalogFilter("noticias  SAO")(channel));
  assert.ok(catalogFilter("sa\u0303o")(channel));
  assert.ok(!catalogFilter("noticias sul")(channel));
});
test("M3U usa tvg-name como alternativa e contabiliza entradas incompletas", () => {
  const result = parseM3U('\uFEFF#extinf:-1 TVG-NAME="Sul, TV" GROUP-TITLE=Local,\r\nhttps://example.org/a\n#EXTINF:-1,Incomplete');
  assert.equal(result.entries[0].name, "Sul, TV");
  assert.equal(result.entries[0].group, "Local");
  assert.equal(result.invalid, 1);
  assert.equal(attrsFromExtinf("#EXTINF:-1,Canal tvg-id=no")["tvg-id"], undefined);
});
test("XMLTV recusa datas impossíveis e fusos inválidos", () => {
  for (const value of ["20260230195500","20260228195500 +2460","20260101246000","202600011100","20261201203000 text"])
    assert.ok(Number.isNaN(parseXmltvDate(value)));
  assert.equal(parseXmltvDate("202402291900 GMT"),Date.UTC(2024,1,29,19));
});
test("guia escolhe o programa mais recente e respeita o fim da transmissão", () => {
  const programs=[{start:1,stop:12},{start:3,stop:9},{start:18,stop:null}];
  const guide={programmes:new Map([["a",programs]])};
  const item={tvgId:"a"};
  assert.deepEqual(scheduleFor(item,guide,3),{now:programs[1],next:programs[2]});
  assert.equal(scheduleFor(item,guide,9).now,programs[0]);
  assert.equal(scheduleFor(item,guide,12).now,null);
  assert.deepEqual(scheduleFor(item,guide,18),{now:null,next:null});
});
test("M3U aceita linhas CR e distingue o limite exato de um corte", () => {
  const playlist = "#EXTINF:-1,Bin\rhttps://example.org/\0x\r#EXTINF:-1,OK\rhttps://example.org/b";
  const list = parseM3U(playlist, { maxItems:1 });
  assert.equal(list.invalid, 1);
  assert.equal(list.entries[0].name, "OK");
  assert.equal(list.truncated, false);
  assert.equal(parseM3U(playlist + "\r#EXTINF:-1,Extra\rhttps://example.org/c", { maxItems:1 }).truncated, true);
});
