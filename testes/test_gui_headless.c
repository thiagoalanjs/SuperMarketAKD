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
   GdkPixbuf*pix=picture(v[6],44);assert(pix);assert(gdk_pixbuf_get_width(pix)<=44&&gdk_pixbuf_get_height(pix)<=44);g_object_unref(pix);
   g_strfreev(v);rows++;
  }
  assert(rows>=289);valid=TRUE;g_strfreev(ls);
 }
 g_free(out);g_free(err);g_clear_error(&e);finished=TRUE;
}
int main(void){
 setlocale(LC_NUMERIC,"C");GtkCssProvider*p=gtk_css_provider_new();GError*e=NULL;
 assert(gtk_css_provider_load_from_data(p,css,-1,&e));g_object_unref(p);
 gint64 c;assert(amount_cents("12,99",&c)&&c==1299);assert(amount_cents("12.9",&c)&&c==1290);
 assert(amount_cents("0",&c)&&c==0);assert(!amount_cents("-1",&c));assert(!amount_cents("1,234",&c));assert(!amount_cents("NaN",&c));assert(!amount_cents("1000000,01",&c));
 assert(safe_image("7896791904336.jpg"));assert(!safe_image("../produto.jpg"));
 assert(!safe_image("https://example.com/a.jpg"));
 const gchar*args[]={"./supermarket-worker","init",NULL};gchar*out=NULL;assert(local(args,&out));g_free(out);
 GSubprocess*proc=g_subprocess_new(G_SUBPROCESS_FLAGS_STDOUT_PIPE|G_SUBPROCESS_FLAGS_STDERR_PIPE,&e,"./supermarket-worker","list",NULL);assert(proc);
 g_subprocess_communicate_utf8_async(proc,NULL,NULL,on_list,NULL);
 while(!finished)g_main_context_iteration(NULL,TRUE);
 assert(valid);g_object_unref(proc);
 puts("CSS, conversão monetária, caminho de imagem, GIO, protocolo e miniaturas do catálogo aprovados.");
 return 0;
}
