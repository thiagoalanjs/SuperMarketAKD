#include "../native/supermarket.c"
#include <assert.h>
static gboolean finished, valid;
static void on_list(GObject*o,GAsyncResult*r,gpointer d){
 (void)d;gchar*out=NULL,*err=NULL;GError*e=NULL;
 if(g_subprocess_communicate_utf8_finish(G_SUBPROCESS(o),r,&out,&err,&e)&&g_subprocess_get_successful(G_SUBPROCESS(o))&&g_str_has_prefix(out,"AKDSTORE1\n")){
  gchar**ls=g_strsplit(out,"\n",-1);int rows=0;
  for(int i=1;ls[i]&&*ls[i];i++){
   gchar**v=NULL;gint64 st,p,mn,rf,ts;
   assert(read_row(ls[i],&v,&st,&p,&mn,&rf,&ts));
   gchar *original=g_build_filename("dados","imagens",v[6],NULL);
   GdkPixbuf *raw=gdk_pixbuf_new_from_file_at_scale(original,44,44,TRUE,NULL);assert(raw);g_object_unref(raw);g_free(original);
   GdkPixbuf*pix=picture(v[6],44);assert(pix);assert(gdk_pixbuf_get_width(pix)<=44&&gdk_pixbuf_get_height(pix)<=44);g_object_unref(pix);
   g_strfreev(v);rows++;
  }
  assert(rows==289);printf("PASS|GUI-04|289 arquivos de imagem decodificados; miniaturas <= 44 px\n");valid=TRUE;g_strfreev(ls);
 }
 g_free(out);g_free(err);g_clear_error(&e);finished=TRUE;
}
int main(void){
 printf("GTK runtime %u.%u.%u\n",gtk_get_major_version(),gtk_get_minor_version(),gtk_get_micro_version());
 setlocale(LC_NUMERIC,"C");GtkCssProvider*p=gtk_css_provider_new();GError*e=NULL;
 assert(gtk_css_provider_load_from_data(p,css,-1,&e));g_object_unref(p);puts("PASS|GUI-01|CSS GTK3 aceito pelo parser");
 gint64 c;assert(amount_cents("12,99",&c)&&c==1299);assert(amount_cents("12.9",&c)&&c==1290);
 assert(amount_cents("0",&c)&&c==0);assert(!amount_cents("-1",&c));assert(!amount_cents("1,234",&c));assert(!amount_cents("NaN",&c));assert(!amount_cents("1000000,01",&c));
 puts("PASS|GUI-02|7 verificações de conversão monetária aprovadas");
 assert(safe_image("7896791904336.jpg"));assert(!safe_image("../produto.jpg"));
 assert(!safe_image("https://example.com/a.jpg"));
 puts("PASS|GUI-03|3 verificações de nome de arquivo aprovadas");
 const gchar*args[]={"./supermarket-worker","init",NULL};gchar*out=NULL;assert(local(args,&out));g_free(out);
 GSubprocess*proc=g_subprocess_new(G_SUBPROCESS_FLAGS_STDOUT_PIPE|G_SUBPROCESS_FLAGS_STDERR_PIPE,&e,"./supermarket-worker","list",NULL);assert(proc);
 g_subprocess_communicate_utf8_async(proc,NULL,NULL,on_list,NULL);
 while(!finished)g_main_context_iteration(NULL,TRUE);
 assert(valid);g_object_unref(proc);
 puts("PASS|GUI-05|GIO executou worker nativo de forma assíncrona e leu o protocolo");
 gchar*h=history_text("AKDHIST1\n");assert(strstr(h,"Nenhuma movimentação realizada."));g_free(h);
 h=history_text("AKDHIST1");assert(strstr(h,"Nenhuma movimentação realizada."));g_free(h);
 h=history_text("AKDHIST1\n-2\t25/12/2026 17:00:00\tVenda\n12\t25/12/2026 16:00:00\tEntrada\n");
 assert(strstr(h,"-2")&&strstr(h,"+12")&&!strstr(h,"Nenhuma movimentação"));g_free(h);
 puts("PASS|GUI-06|FUNC-002: histórico vazio com e sem quebra de linha e histórico preenchido");
 GtkListStore*m=gtk_list_store_new(3,G_TYPE_STRING,G_TYPE_STRING,G_TYPE_STRING);
 GtkTreeIter row;gtk_list_store_append(m,&row);gtk_list_store_set(m,&row,0,"Setor antigo QA",1,"Marca cadastrada",2,"Embalagem cadastrada",-1);
 gtk_list_store_append(m,&row);gtk_list_store_set(m,&row,0,"Bebidas",1,"Marca cadastrada",2,"Embalagem cadastrada",-1);
 GPtrArray*a=catalog_options(GTK_TREE_MODEL(m),0,cats);assert(a->len==13&&option_present(a,"Setor antigo QA")&&option_present(a,"Bebidas"));g_ptr_array_unref(a);
 a=catalog_options(GTK_TREE_MODEL(m),1,brand_defaults);assert(a->len==3&&option_present(a,"Marca cadastrada")&&option_present(a,"Genérico"));g_ptr_array_unref(a);
 a=catalog_options(GTK_TREE_MODEL(m),2,pack_defaults);assert(a->len==G_N_ELEMENTS(pack_defaults)&&option_present(a,"Embalagem cadastrada")&&option_present(a,"unidade"));g_ptr_array_unref(a);g_object_unref(m);
 puts("PASS|GUI-07|Opções construídas do catálogo completo, sem duplicatas; setores históricos, marcas, embalagens e padrões");
 puts("CSS, conversão monetária, caminho de imagem, GIO, protocolo e miniaturas do catálogo aprovados.");
 return 0;
}
