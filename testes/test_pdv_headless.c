#include "../native/pdv.c"
#include <assert.h>
#include <stdio.h>
int main(void){
 GtkCssProvider*p=gtk_css_provider_new();GError*e=NULL;assert(gtk_css_provider_load_from_data(p,css,-1,&e));g_object_unref(p);
 puts("PASS|PDV-G01|CSS aceito pelo GTK3 sem display");
 gint64 c;assert(cents("100,00",&c)&&c==10000);assert(cents("12.9",&c)&&c==1290);assert(cents("0,01",&c)&&c==1);
 assert(!cents("1,234",&c));assert(!cents("-1",&c));assert(!cents("0",&c));assert(!cents("NaN",&c));assert(!cents("40000000000,01",&c));
 puts("PASS|PDV-G02|Conversão monetária exata em centavos e rejeição de formatos inválidos");
 gchar*s=NULL,*cx=NULL;gint64 v,pago,troco,t;
 assert(parse_header("AKDPDV1\tVENDIDO\tCAIXA-01\t2598\t3000\t402\t1798236337",&s,&cx,&v,&pago,&troco,&t));
 assert(!strcmp(s,"VENDIDO")&&v==2598&&pago==3000&&troco==402);g_free(s);g_free(cx);
 assert(!parse_header("AKDPDV1\tINVALIDO\tCAIXA-01\t2598\t3000\t402\t1798236337",&s,&cx,&v,&pago,&troco,&t));
 puts("PASS|PDV-G03|Protocolo de resumo validado; estado desconhecido rejeitado");
 assert(write_receipt_pdf("comprovante-teste.pdf","PDVAKD | COMPROVANTE NÃO FISCAL\nFIXTURE DE TESTE\nTOTAL R$ 25,98\nRecebido (simulado) R$ 30,00\nTroco R$ 4,02\n"));
 FILE*f=fopen("comprovante-teste.pdf","rb");assert(f);char magic[6]={0};assert(fread(magic,1,5,f)==5&&!strcmp(magic,"%PDF-"));fclose(f);
 puts("PASS|PDV-G04|PDF não fiscal gerado pelo mesmo renderizador Cairo/Pango, sem impressora");
 return 0;
}
