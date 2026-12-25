/* Run against a temporary PDV lab, never the operational database. */
#include "../native/pdv.c"
#include <assert.h>
#include <stdio.h>

typedef struct { gboolean done,ok; gchar *out; } Result;
static void result_cb(GObject*obj,GAsyncResult*r,gpointer data){
 Result*res=data;res->ok=worker_result(G_SUBPROCESS(obj),r,&res->out);res->done=TRUE;
}
static void wait_for(gboolean*done){
 gint64 end=g_get_monotonic_time()+30*G_TIME_SPAN_SECOND;
 while(!*done&&g_get_monotonic_time()<end){
  while(g_main_context_iteration(NULL,FALSE)){}
  g_usleep(1000);
 }
 assert(*done);
}
static void check_async(const char*uuid,const char*sku,gboolean expected,const char*message){
 const char*args[]={"./pdv-worker","add",uuid,sku,"1",NULL};GError*err=NULL;
 GSubprocess*p=g_subprocess_newv(args,G_SUBPROCESS_FLAGS_STDOUT_PIPE|G_SUBPROCESS_FLAGS_STDERR_PIPE,&err);
 assert(p&&!err);Result res={0};
 g_subprocess_communicate_utf8_async(p,NULL,NULL,result_cb,&res);
 wait_for(&res.done);
 assert(res.ok==expected&&strstr(res.out,message));
 g_free(res.out);g_object_unref(p);
}
static void wait_ui(void){
 gint64 end=g_get_monotonic_time()+30*G_TIME_SPAN_SECOND;
 while(busy&&g_get_monotonic_time()<end){
  while(g_main_context_iteration(NULL,FALSE)){}
  g_usleep(1000);
 }
 assert(!busy);
}
int main(int argc,char**argv){
 if(argc==2&&!strcmp(argv[1],"--visual")){
  if(!gtk_init_check(NULL,NULL)){puts("BLOCK|PDV-V01|Sessão gráfica GTK indisponível");return 77;}
  assert(pdv_gui_open("CAIXA-VISUAL","")==1);
  assert(state&&!strcmp(state,"ABERTO"));
  gtk_button_clicked(GTK_BUTTON(add_btn));
  assert(strstr(gtk_label_get_text(GTK_LABEL(status)),"Informe SKU/EAN"));
  gtk_entry_set_text(GTK_ENTRY(code),"SKU-0001");
  gtk_button_clicked(GTK_BUTTON(add_btn));assert(busy);wait_ui();
  assert(total==1299&&gtk_tree_model_iter_n_children(GTK_TREE_MODEL(model),NULL)==1);
  assert(strstr(gtk_label_get_text(GTK_LABEL(status)),"item incluído"));
  gtk_entry_set_text(GTK_ENTRY(code),"SKU-0001");
  g_signal_emit_by_name(code,"activate");assert(busy);wait_ui();
  assert(total==1299&&gtk_tree_model_iter_n_children(GTK_TREE_MODEL(model),NULL)==1);
  assert(strstr(gtk_label_get_text(GTK_LABEL(status)),"Estoque insuficiente"));
  assert(gtk_style_context_has_class(gtk_widget_get_style_context(status),"error"));
  puts("PASS|PDV-V01|Clique Adicionar e Enter acionam callback real, atualizam total e exibem rejeição.");
  return 0;
 }
 gchar*uuid=g_uuid_string_random();const char*args[]={"./pdv-worker","new",uuid,"CAIXA-TESTE",NULL};gchar*out=NULL;
 assert(command(args,&out));g_free(out);
 check_async(uuid,"SKU-0001",TRUE,"item incluído");
 check_async(uuid,"SKU-0001",FALSE,"Estoque insuficiente");
 check_async(uuid,"SKU-NAO-EXISTE",FALSE,"Produto inexistente");
 const char*summary[]={"./pdv-worker","summary",uuid,NULL};
 assert(command(summary,&out));assert(strstr(out,"\t1299\t0\t0\t0"));assert(strstr(out,"SKU-0001"));
 g_free(out);g_free(uuid);
 puts("PASS|PDV-A01|Worker akdLang real via GIO assíncrono: inclusão, falta de estoque, código inexistente e resumo.");
 return 0;
}
