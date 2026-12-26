from pathlib import Path
s=Path('test.c').read_text().split('int main(){')[0]
s=s.replace('enum {N=13230000};','enum {N=13230000};\nstatic unsigned char *data,*map;')
s=s.replace('for(int i=0;i<n;i++)assert(a[i]==i*400000);','assert(!memcmp(a,map+4136,128));')
s=s.replace('for(int i=0;i<n;i++){assert(c[i].start==i*N/128);assert(c[i].stop==(i+1)*N/128);}','assert(!memcmp(c,map+40+t*1024,1024));')
s=s.replace('assert(d[t][i]==value(t,a+i))','assert(!memcmp(&d[t][i],data+(161608+a+i)*16+4*t,2))')
s+="""
int main(){
 FILE *f=fopen("stress.wav","rb");assert(f);fseek(f,44,SEEK_SET);
 data=malloc(216877280);assert(fread(data,1,216877280,f)==216877280);fclose(f);
 map=malloc(4268);f=fopen("map.bin","rb");assert(fread(map,1,4268,f)==4268);fclose(f);
 usb=ctrl;flags=U4_IN;empty=1;sp.open=1;sp.input=1;tempo=800;
 sp_begin();sp_begin();assert(sp.state==SP_REC);
 for(int j=0,i=0;j<13554830&&sp.state!=SP_IDLE;i++){
    int n=44+(i%10==9);if(j+n>13554830)n=13554830-j;
    rx_packet(data+j*16,n);j+=n;
    if(i%6==0)spool_service();
 }
 for(int i=0;i<10&&sp.state!=SP_IDLE;i++)spool_service();
 printf("STRESS512 %s (%d frames, %d markers, %d clips, tempo x10 %d)\\n",sp.msg,tot,marked*32,stage[0]+stage[1]+stage[2]+stage[3],tempo);
 assert(tempo==1200&&tot==N&&looped==1&&marked==1&&edits==0&&!strcmp(sp.msg,"RESTORED"));
 for(int i=0;i<4;i++)assert(stage[i]==128);
 free(data);free(map);
}
"""
Path('old_import.c').write_text(s)
