#include "cloud360.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static CloudItem items[8];
static int collect(const CloudItem *item,void *ctx) {
    size_t *size=(size_t *)ctx;
    assert(*size<8);
    items[(*size)++]=*item;
    return 0;
}
static void repeat(FILE *file,size_t n) {
    while (n--) fputc('x', file);
}
int main(void) {
    const char *path="playlist-regression.m3u";
    FILE *out=fopen(path,"wb");
    assert(out);
    fputs("\xef\xbb\xbf#extinf:-1 TVG-NAME = 'TV, Sul' GROUP-TITLE=Noticias x-tvg-id=wrong TVG-ID = \"tv.br\",\r\n"
          "https://example.invalid/1.ts?sig=aa%2Bbb\r\n"
          "#EXTINF:-1 group-title=Filmes,Ferias, Parte 2\nhttps://example.invalid/2\n"
          "#EXTINF:-1,Parte 2\nhttps://example.invalid/2\n"
          "#EXTINF:-1 tvg-name=\"tvg-id=wrong\",D'Agua, tvg-id=no\n#EXTGRP:  TV Local  \nclip.wmv\n"
          "#EXTINF:-1,Too long\n",out);
    repeat(out,sizeof items[0].url);
    fputs("\n#EXTINF:-1,Too long for buffer\n",out);
    repeat(out,4095);
    fputs("#EXTINF:-1,Fragment\nhttps://example.invalid/orphan\n",out);
    fputs("#EXTINF:-1,Binary\nhttps://example.invalid/",out);
    fputc(0,out);
    fputs("rest\n#EXTINF:-1,Missing URL\n#EXTINF:-1,Boundary\n",out);
    repeat(out,sizeof items[0].url-1);
    fputs("\n#EXTINF:-1,Last\nhttps://example.invalid/live.ts",out);
    assert(!fclose(out));
    size_t count=0,skipped=0;
    assert(cloud_visit_m3u_report(path,collect,&count,&skipped)==0);
    assert(count==6&&skipped==4);
    assert(!strcmp(items[0].name,"TV, Sul")&&!strcmp(items[0].group,"Noticias"));
    assert(!strcmp(items[0].tvg_id,"tv.br")&&!strcmp(items[0].url,"https://example.invalid/1.ts?sig=aa%2Bbb"));
    assert(!strcmp(items[1].group,"Filmes")&&!strcmp(items[1].name,"Ferias, Parte 2"));
    assert(cloud_item_id(items+1)==cloud_item_id(items+2));
    assert(!strcmp(items[3].group,"TV Local")&&!strcmp(items[3].name,"D'Agua, tvg-id=no")&&!items[3].tvg_id[0]);
    assert(strlen(items[4].url)==sizeof items[4].url-1);
    assert(!strcmp(items[5].name,"Last"));
    CloudCatalog small;
    cloud_init(&small,items,1);
    assert(cloud_load_m3u(&small,path)==-2&&small.count==1);
    assert(!remove(path));
    puts("Playlist parsing and stable IDs OK");
}
