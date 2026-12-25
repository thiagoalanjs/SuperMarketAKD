/* GTK presentation only: cart, totals, validation and transactions live in akdLang. */
#include <gtk/gtk.h>
#include <gio/gio.h>
#include <cairo-pdf.h>
#include <stdint.h>
#include <errno.h>
#include <string.h>
#include <sys/stat.h>

enum {SKU,NAME,QTY,UNIT,SUBTOTAL,COLS};
static GtkWidget *win,*code,*qty,*cash,*status,*state_label,*total_label,*change_label,*cart_id,*tree;
static GtkWidget *add_btn,*remove_btn,*pay_btn,*cancel_btn,*new_btn,*pdf_btn;
static GtkListStore *model;
static gchar *id,*cashier,*state;
static gint64 total,paid,change,stamp;
static gboolean busy;
static GSubprocess *pending;
static const char css[]=
 "window{background:#edf3ef;color:#153c33;font-family:Sans;font-size:14px;}"
 "headerbar{background:#143b31;color:#fff;border:0;text-shadow:none;}"
 "headerbar .title,headerbar .subtitle{color:#fff;}"
 "label{color:#173e33;} .headline{font-size:30px;font-weight:bold;}"
 ".small{font-size:12px;color:#4d6d61;} .feedback{padding:10px;border-radius:8px;background:#e5f1e9;color:#174435;font-weight:bold;} .feedback.error{background:#fff0ee;color:#a32920;} .feedback.waiting{background:#fff4d8;color:#74510d;} .card{background:#ffffff;border:1px solid #cce0d4;border-radius:14px;padding:18px;}"
 ".big{font-size:34px;font-weight:700;color:#176745;}"
 "entry,spinbutton{background-image:none;background-color:#fff;color:#18372c;border:1px solid #b8d3c3;border-radius:8px;padding:8px;caret-color:#173e33;}"
 "button{background-image:none;background-color:#e5f1e9;color:#174435;border:1px solid #bdd6c6;border-radius:8px;text-shadow:none;font-weight:bold;padding:10px;}"
 "button.primary{background-color:#1a744c;color:white;border-color:#1a744c;}button.primary label{color:white;}"
 "button:disabled,button:disabled label{background-color:#e7ece9;color:#8b9f94;}"
 "treeview{background-color:white;color:#173e33;}treeview:selected{background-color:#c6e7d4;color:#173e33;}"
 "treeview header button{background-color:#e3eee7;color:#173e33;}";

static GtkWidget *box(GtkOrientation o,int gap,const char*klass){GtkWidget*w=gtk_box_new(o,gap);if(klass)gtk_style_context_add_class(gtk_widget_get_style_context(w),klass);return w;}
static void pack(GtkWidget*b,GtkWidget*w,gboolean expand){gtk_box_pack_start(GTK_BOX(b),w,expand,expand,0);}
static GtkWidget *label(const char*s,const char*k){GtkWidget*w=gtk_label_new(s);gtk_label_set_xalign(GTK_LABEL(w),0);gtk_label_set_line_wrap(GTK_LABEL(w),TRUE);if(k)gtk_style_context_add_class(gtk_widget_get_style_context(w),k);return w;}
static GtkWidget *button(const char*s,gboolean primary){GtkWidget*w=gtk_button_new_with_label(s);if(primary)gtk_style_context_add_class(gtk_widget_get_style_context(w),"primary");return w;}
static void tell(const char*s){
 GtkStyleContext*style=gtk_widget_get_style_context(status);
 gtk_style_context_remove_class(style,"error");gtk_style_context_remove_class(style,"waiting");
 if(s&&(g_str_has_prefix(s,"ERRO:")||g_str_has_prefix(s,"Informe")||g_str_has_prefix(s,"Selecione")))gtk_style_context_add_class(style,"error");
 else if(busy)gtk_style_context_add_class(style,"waiting");
 gtk_label_set_text(GTK_LABEL(status),s?s:"");
}
static gchar *money(gint64 v){return g_strdup_printf("R$ %"G_GINT64_FORMAT",%02"G_GINT64_FORMAT,v/100,v%100);}
static gboolean integer(const char*s,gint64*v){
 if(!s||!*s)return FALSE;
 for(const char*p=s;*p;p++)if(!g_ascii_isdigit(*p))return FALSE;
 errno=0;char*end;*v=g_ascii_strtoll(s,&end,10);return !errno&&!*end&&*v>=0;
}
static gboolean cents(const char*s,gint64*v){
 if(!s||!*s||strlen(s)>16)return FALSE;
 gint64 a=0,b=0;int w=0,f=0;gboolean sep=FALSE;
 for(const char*p=s;*p;p++){if(*p==','||*p=='.'){if(sep||!w)return FALSE;sep=TRUE;continue;}if(!g_ascii_isdigit(*p))return FALSE;
 if(sep){if(++f>2)return FALSE;b=b*10+*p-'0';}else{if(++w>11)return FALSE;a=a*10+*p-'0';}}
 if(!w||(sep&&!f))return FALSE;
 if(f==1)b*=10;
 *v=a*100+b;return *v>0&&*v<=4000000000000LL;
}
static gboolean command(const gchar*const*args,gchar**out){
 GError*e=NULL;gchar*err=NULL;*out=NULL;
 GSubprocess*p=g_subprocess_newv(args,G_SUBPROCESS_FLAGS_STDOUT_PIPE|G_SUBPROCESS_FLAGS_STDERR_PIPE,&e);
 if(!p){*out=g_strdup("ERRO: não foi possível iniciar o worker.");g_clear_error(&e);return FALSE;}
 gboolean ok=g_subprocess_communicate_utf8(p,NULL,NULL,out,&err,&e)&&g_subprocess_get_successful(p);
 if(!*out||!**out){g_free(*out);*out=g_strdup("ERRO: worker sem resposta válida.");ok=FALSE;}
 g_strstrip(*out);g_free(err);g_clear_error(&e);g_object_unref(p);return ok;
}
static void controls(void){
 gboolean open=!busy&&state&&!strcmp(state,"ABERTO");
 gtk_widget_set_sensitive(add_btn,open);gtk_widget_set_sensitive(remove_btn,open);
 gtk_widget_set_sensitive(pay_btn,open&&total>0);gtk_widget_set_sensitive(cancel_btn,open);
 gtk_widget_set_sensitive(new_btn,!busy&&(!state||strcmp(state,"ABERTO")));
 gtk_widget_set_sensitive(pdf_btn,!busy&&state&&!strcmp(state,"VENDIDO"));
 gtk_widget_set_sensitive(code,open);gtk_widget_set_sensitive(qty,open);gtk_widget_set_sensitive(cash,open);
}
static gboolean parse_header(const char*s,gchar**st,gchar**cx,gint64*v,gint64*p,gint64*c,gint64*t){
 gchar**f=g_strsplit(s,"\t",-1);
 gboolean ok=g_strv_length(f)==7&&!strcmp(f[0],"AKDPDV1")&&(!strcmp(f[1],"ABERTO")||!strcmp(f[1],"VENDIDO")||!strcmp(f[1],"CANCELADO"))&&integer(f[3],v)&&integer(f[4],p)&&integer(f[5],c)&&integer(f[6],t);
 if(ok){*st=g_strdup(f[1]);*cx=g_strdup(f[2]);}
 g_strfreev(f);return ok;
}
static gboolean refresh(void){
 const char*args[]={"./pdv-worker","summary",id,NULL};gchar*out=NULL;
 if(!command(args,&out)){tell(out);g_free(out);return FALSE;}
 gchar**lines=g_strsplit(out,"\n",-1);g_free(out);gchar*s=NULL,*cx=NULL;gint64 v,p,c,t;
 if(!parse_header(lines[0],&s,&cx,&v,&p,&c,&t)){tell("ERRO: resumo inválido.");g_strfreev(lines);return FALSE;}
 // Validate all rows before replacing the visible cart.
 for(int j=1;lines[j];j++){gchar**f=g_strsplit(lines[j],"\t",-1);gint64 q,u,z;
 gboolean ok=g_strv_length(f)==5&&integer(f[2],&q)&&integer(f[3],&u)&&integer(f[4],&z);
 g_strfreev(f);if(!ok){g_free(s);g_free(cx);g_strfreev(lines);tell("ERRO: item inválido no resumo.");return FALSE;}}
 gtk_list_store_clear(model);
 for(int j=1;lines[j];j++){gchar**f=g_strsplit(lines[j],"\t",-1);gint64 u=0,z=0;integer(f[3],&u);integer(f[4],&z);
 gchar*unit=money(u),*sub=money(z);GtkTreeIter it;gtk_list_store_append(model,&it);gtk_list_store_set(model,&it,SKU,f[0],NAME,f[1],QTY,f[2],UNIT,unit,SUBTOTAL,sub,-1);g_free(unit);g_free(sub);g_strfreev(f);}
 g_strfreev(lines);g_free(state);state=s;g_free(cashier);cashier=cx;total=v;paid=p;change=c;stamp=t;
 gchar*text=g_strdup_printf("%s  •  %s",cashier,state);gtk_label_set_text(GTK_LABEL(state_label),text);g_free(text);
 gtk_label_set_text(GTK_LABEL(cart_id),id);text=money(total);gtk_label_set_text(GTK_LABEL(total_label),text);g_free(text);
 text=money(change);gtk_label_set_text(GTK_LABEL(change_label),text);g_free(text);controls();return TRUE;
}
static void mutate(const gchar*const*args){
 gchar*out=NULL;gboolean ok=command(args,&out);if(!ok||refresh())tell(out);g_free(out);
}
static gboolean open_cart(void){
 gchar*next=g_uuid_string_random();const char*args[]={"./pdv-worker","new",next,cashier,NULL};gchar*out=NULL;
 if(!command(args,&out)){tell(out);g_free(out);g_free(next);return FALSE;}
 g_free(id);id=next;gboolean ok=refresh();if(ok){tell(out);gtk_entry_set_text(GTK_ENTRY(cash),"");gtk_widget_grab_focus(code);}g_free(out);return ok;
}
// Keep scanner input responsive while the akdLang subprocess checks stock and price.
static gboolean worker_result(GSubprocess*p,GAsyncResult*r,gchar**out){
 gchar*err=NULL;GError*e=NULL;*out=NULL;
 gboolean ok=g_subprocess_communicate_utf8_finish(p,r,out,&err,&e)&&g_subprocess_get_successful(p);
 if(!*out||!**out){g_free(*out);*out=g_strdup("ERRO: worker sem resposta válida.");ok=FALSE;}
 g_strstrip(*out);
 if(!ok&&!g_str_has_prefix(*out,"ERRO:")){
  gchar*msg=g_strdup_printf("ERRO: %s",*out);g_free(*out);*out=msg;
 }
 g_free(err);g_clear_error(&e);return ok;
}
static void add_done(GObject*obj,GAsyncResult*r,gpointer d){
 (void)d;gchar*out=NULL;
 gboolean ok=worker_result(G_SUBPROCESS(obj),r,&out);
 g_clear_object(&pending);busy=FALSE;
 if(win){
  if(ok){
   gtk_entry_set_text(GTK_ENTRY(code),"");gtk_entry_set_text(GTK_ENTRY(qty),"1");
   if(refresh())tell(out);
   else tell("ERRO: inclusão registrada, mas falhou a atualização do carrinho. Reabra pelo UUID antes de repetir.");
  }else tell(out);
  controls();gtk_widget_grab_focus(code);
 }
 g_free(out);
}
static void add_item(GtkWidget*w,gpointer d){
 (void)w;(void)d;if(busy)return;
 gchar*key=g_strdup(gtk_entry_get_text(GTK_ENTRY(code)));g_strstrip(key);
 const gchar*n=gtk_entry_get_text(GTK_ENTRY(qty));gint64 q;
 if(!*key||!integer(n,&q)||q<1||q>1000){tell("Informe SKU/EAN e quantidade inteira entre 1 e 1000.");g_free(key);return;}
 const char*args[]={"./pdv-worker","add",id,key,n,NULL};GError*e=NULL;
 pending=g_subprocess_newv(args,G_SUBPROCESS_FLAGS_STDOUT_PIPE|G_SUBPROCESS_FLAGS_STDERR_PIPE,&e);g_free(key);
 if(!pending){tell("ERRO: falha ao iniciar o worker PDV.");g_clear_error(&e);return;}
 busy=TRUE;controls();tell("Consultando produto e incluindo no carrinho…");
 g_subprocess_communicate_utf8_async(pending,NULL,NULL,add_done,NULL);
}
static void remove_item(GtkWidget*w,gpointer d){
 (void)w;(void)d;if(busy)return;GtkTreeIter it;GtkTreeModel*m=NULL;
 if(!gtk_tree_selection_get_selected(gtk_tree_view_get_selection(GTK_TREE_VIEW(tree)),&m,&it)){tell("Selecione um item para remover.");return;}
 gchar*sku=NULL;gtk_tree_model_get(m,&it,SKU,&sku,-1);const char*args[]={"./pdv-worker","remove",id,sku,NULL};mutate(args);g_free(sku);
}
static void cancel_cart(GtkWidget*w,gpointer d){(void)w;(void)d;const char*args[]={"./pdv-worker","cancel",id,NULL};mutate(args);}
static void new_cart(GtkWidget*w,gpointer d){(void)w;(void)d;open_cart();}
static void pay_done(GObject*obj,GAsyncResult*r,gpointer d){
 (void)d;gchar*out=NULL,*err=NULL;GError*e=NULL;
 gboolean ok=g_subprocess_communicate_utf8_finish(G_SUBPROCESS(obj),r,&out,&err,&e)&&g_subprocess_get_successful(G_SUBPROCESS(obj));
 g_clear_object(&pending);busy=FALSE;
 if(win){if(refresh()){if(out&&*out){g_strstrip(out);tell(out);}else tell(ok?"Venda confirmada.":"Resposta ausente; confira estado do carrinho antes de repetir.");}controls();}
 g_free(out);g_free(err);g_clear_error(&e);
}
static void checkout(GtkWidget*w,gpointer d){
 (void)w;(void)d;if(busy||!state||strcmp(state,"ABERTO"))return;gint64 p;
 if(!cents(gtk_entry_get_text(GTK_ENTRY(cash)),&p)){tell("Informe valor recebido em reais, por exemplo 100,00.");return;}
 GtkWidget*dlg=gtk_message_dialog_new(GTK_WINDOW(win),GTK_DIALOG_MODAL,GTK_MESSAGE_QUESTION,GTK_BUTTONS_OK_CANCEL,"Dinheiro simulado: confirmar venda e baixa REAL no banco aberto?");
 gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(dlg),"Não há cobrança ou emissão fiscal. O estoque será alterado se a venda for aceita.");
 int response=gtk_dialog_run(GTK_DIALOG(dlg));gtk_widget_destroy(dlg);if(response!=GTK_RESPONSE_OK)return;
 gchar value[32];g_snprintf(value,sizeof(value),"%"G_GINT64_FORMAT,p);
 const char*args[]={"./pdv-worker","checkout",id,value,NULL};GError*e=NULL;
 pending=g_subprocess_newv(args,G_SUBPROCESS_FLAGS_STDOUT_PIPE|G_SUBPROCESS_FLAGS_STDERR_PIPE,&e);
 if(!pending){tell("Falha ao iniciar venda.");g_clear_error(&e);return;}
 busy=TRUE;controls();tell("Finalizando venda na transação SQLite…");g_subprocess_communicate_utf8_async(pending,NULL,NULL,pay_done,NULL);
}
static gboolean write_receipt_pdf(const char*path,const char*text){
 cairo_surface_t*surface=cairo_pdf_surface_create(path,595.0,842.0);cairo_t*cr=cairo_create(surface);
 PangoLayout*layout=pango_cairo_create_layout(cr);PangoFontDescription*font=pango_font_description_from_string("Monospace 10");
 pango_layout_set_font_description(layout,font);pango_layout_set_width(layout,520*PANGO_SCALE);pango_layout_set_ellipsize(layout,PANGO_ELLIPSIZE_END);
 gchar**lines=g_strsplit(text,"\n",-1);guint count=g_strv_length(lines);
 for(guint page=0;page<(count+29)/30;page++){
  double y=40;for(guint i=page*30;i<count&&i<(page+1)*30;i++){pango_layout_set_text(layout,lines[i],-1);cairo_move_to(cr,36,y);pango_cairo_show_layout(cr,layout);y+=22;}
  cairo_show_page(cr);
 }
 g_strfreev(lines);pango_font_description_free(font);g_object_unref(layout);gboolean ok=cairo_status(cr)==CAIRO_STATUS_SUCCESS;
 cairo_destroy(cr);cairo_surface_finish(surface);ok=ok&&cairo_surface_status(surface)==CAIRO_STATUS_SUCCESS;cairo_surface_destroy(surface);return ok;
}
static void receipt(GtkWidget*w,gpointer d){
 (void)w;(void)d;if(!state||strcmp(state,"VENDIDO"))return;
 GtkWidget*dlg=gtk_file_chooser_dialog_new("Salvar comprovante não fiscal",GTK_WINDOW(win),GTK_FILE_CHOOSER_ACTION_SAVE,"Cancelar",GTK_RESPONSE_CANCEL,"Salvar PDF",GTK_RESPONSE_ACCEPT,NULL);
 gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(dlg),TRUE);gchar*name=g_strdup_printf("PDVAKD-%s.pdf",id);gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(dlg),name);g_free(name);
 if(gtk_dialog_run(GTK_DIALOG(dlg))==GTK_RESPONSE_ACCEPT){
 gchar*path=gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));GString*t=g_string_new("PDVAKD | COMPROVANTE NÃO FISCAL\nLABORATÓRIO — PAGAMENTO SIMULADO\n");
 GDateTime*dt=g_date_time_new_from_unix_local(stamp);gchar*ts=dt?g_date_time_format(dt,"%d/%m/%Y %H:%M:%S"):g_strdup("—");
 g_string_append_printf(t,"Caixa: %s\nVenda: %s\nData: %s\n\n",cashier,id,ts);g_free(ts);if(dt)g_date_time_unref(dt);
 GtkTreeIter it;gboolean valid=gtk_tree_model_get_iter_first(GTK_TREE_MODEL(model),&it);
 while(valid){gchar*sku,*n,*q,*u,*sub;gtk_tree_model_get(GTK_TREE_MODEL(model),&it,SKU,&sku,NAME,&n,QTY,&q,UNIT,&u,SUBTOTAL,&sub,-1);
 g_string_append_printf(t,"%s | %s\n%s x %s = %s\n",sku,n,q,u,sub);g_free(sku);g_free(n);g_free(q);g_free(u);g_free(sub);valid=gtk_tree_model_iter_next(GTK_TREE_MODEL(model),&it);}
 gchar*a=money(total),*b=money(paid),*c=money(change);g_string_append_printf(t,"\nTOTAL %s\nRecebido (simulado) %s\nTroco %s\n",a,b,c);g_free(a);g_free(b);g_free(c);
 gboolean ok=path&&write_receipt_pdf(path,t->str);tell(ok?"Comprovante PDF não fiscal salvo.":"Não foi possível salvar PDF.");g_string_free(t,TRUE);g_free(path);}
 gtk_widget_destroy(dlg);
}
static gboolean delete_window(GtkWidget*w,GdkEvent*event,gpointer d){(void)w;(void)event;(void)d;if(busy){tell("Aguarde a conclusão da operação.");return TRUE;}return FALSE;}
static void closed(GtkWidget*w,gpointer d){(void)w;(void)d;win=NULL;gtk_main_quit();}
static void column(const char*title,int index,gboolean expand){GtkCellRenderer*r=gtk_cell_renderer_text_new();GtkTreeViewColumn*c=gtk_tree_view_column_new_with_attributes(title,r,"text",index,NULL);gtk_tree_view_column_set_expand(c,expand);gtk_tree_view_column_set_resizable(c,TRUE);gtk_tree_view_append_column(GTK_TREE_VIEW(tree),c);}
int64_t pdv_gui_open(const char*cx,const char*resume){
 umask(0077);if(!gtk_init_check(NULL,NULL))return 0;
 GtkCssProvider*p=gtk_css_provider_new();GError*e=NULL;if(!gtk_css_provider_load_from_data(p,css,-1,&e)){g_warning("CSS: %s",e->message);g_clear_error(&e);}gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),GTK_STYLE_PROVIDER(p),GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);g_object_unref(p);
 cashier=g_strdup(cx);win=gtk_window_new(GTK_WINDOW_TOPLEVEL);gtk_window_set_default_size(GTK_WINDOW(win),1120,720);
 GtkWidget*h=gtk_header_bar_new();gtk_header_bar_set_title(GTK_HEADER_BAR(h),"PDVAKD | Caixa");gtk_header_bar_set_subtitle(GTK_HEADER_BAR(h),"SuperMarketAKD • akdLang • laboratório");gtk_header_bar_set_show_close_button(GTK_HEADER_BAR(h),TRUE);gtk_window_set_titlebar(GTK_WINDOW(win),h);
 g_signal_connect(win,"delete-event",G_CALLBACK(delete_window),NULL);g_signal_connect(win,"destroy",G_CALLBACK(closed),NULL);
 GtkWidget*root=box(GTK_ORIENTATION_VERTICAL,12,NULL);gtk_container_set_border_width(GTK_CONTAINER(root),22);gtk_container_add(GTK_CONTAINER(win),root);
 GtkWidget*head=box(GTK_ORIENTATION_HORIZONTAL,12,NULL);pack(root,head,FALSE);pack(head,label("Ponto de venda","headline"),TRUE);state_label=label("Inicializando…","small");pack(head,state_label,FALSE);
 pack(root,label("LABORATÓRIO • Dinheiro simulado; a confirmação altera o estoque do banco compartilhado. Sem pagamento ou documento fiscal.","small"),FALSE);
 cart_id=label("—","small");gtk_label_set_selectable(GTK_LABEL(cart_id),TRUE);pack(root,cart_id,FALSE);
 GtkWidget*body=box(GTK_ORIENTATION_HORIZONTAL,14,NULL);pack(root,body,TRUE);
 GtkWidget*left=box(GTK_ORIENTATION_VERTICAL,10,"card");pack(body,left,TRUE);
 pack(left,label("Leitura de código de barras / SKU",NULL),FALSE);GtkWidget*scan=box(GTK_ORIENTATION_HORIZONTAL,8,NULL);pack(left,scan,FALSE);
 code=gtk_entry_new();gtk_entry_set_placeholder_text(GTK_ENTRY(code),"Digite ou escaneie o EAN e pressione Enter");gtk_entry_set_max_length(GTK_ENTRY(code),24);pack(scan,code,TRUE);
 qty=gtk_entry_new();gtk_entry_set_text(GTK_ENTRY(qty),"1");gtk_entry_set_max_length(GTK_ENTRY(qty),4);gtk_entry_set_width_chars(GTK_ENTRY(qty),5);pack(scan,qty,FALSE);
 add_btn=button("Adicionar",TRUE);pack(scan,add_btn,FALSE);
 status=label("Preparando banco…","feedback");gtk_label_set_selectable(GTK_LABEL(status),TRUE);pack(left,status,FALSE);
 model=gtk_list_store_new(COLS,G_TYPE_STRING,G_TYPE_STRING,G_TYPE_STRING,G_TYPE_STRING,G_TYPE_STRING);tree=gtk_tree_view_new_with_model(GTK_TREE_MODEL(model));column("SKU",SKU,FALSE);column("Produto",NAME,TRUE);column("Qtd.",QTY,FALSE);column("Unitário",UNIT,FALSE);column("Subtotal",SUBTOTAL,FALSE);
 GtkWidget*scroll=gtk_scrolled_window_new(NULL,NULL);gtk_container_add(GTK_CONTAINER(scroll),tree);pack(left,scroll,TRUE);
 remove_btn=button("Remover selecionado",FALSE);pack(left,remove_btn,FALSE);
 GtkWidget*right=box(GTK_ORIENTATION_VERTICAL,12,"card");gtk_widget_set_size_request(right,290,-1);pack(body,right,FALSE);
 pack(right,label("TOTAL DO CARRINHO","small"),FALSE);total_label=label("R$ 0,00","big");pack(right,total_label,FALSE);
 pack(right,label("Valor recebido em dinheiro (simulado)",NULL),FALSE);cash=gtk_entry_new();gtk_entry_set_placeholder_text(GTK_ENTRY(cash),"0,00");gtk_entry_set_max_length(GTK_ENTRY(cash),16);pack(right,cash,FALSE);
 pay_btn=button("Finalizar venda",TRUE);pack(right,pay_btn,FALSE);pack(right,label("TROCO DA VENDA","small"),FALSE);change_label=label("R$ 0,00","big");pack(right,change_label,FALSE);
 pdf_btn=button("Salvar comprovante PDF",FALSE);pack(right,pdf_btn,FALSE);cancel_btn=button("Cancelar carrinho",FALSE);pack(right,cancel_btn,FALSE);new_btn=button("Novo carrinho",FALSE);pack(right,new_btn,FALSE);

 g_signal_connect(code,"activate",G_CALLBACK(add_item),NULL);g_signal_connect(add_btn,"clicked",G_CALLBACK(add_item),NULL);g_signal_connect(remove_btn,"clicked",G_CALLBACK(remove_item),NULL);g_signal_connect(pay_btn,"clicked",G_CALLBACK(checkout),NULL);g_signal_connect(cancel_btn,"clicked",G_CALLBACK(cancel_cart),NULL);g_signal_connect(new_btn,"clicked",G_CALLBACK(new_cart),NULL);g_signal_connect(pdf_btn,"clicked",G_CALLBACK(receipt),NULL);
 gtk_widget_show_all(win);controls();
 const char*args[]={"./pdv-worker","init",NULL};gchar*out=NULL;if(!command(args,&out)){tell(out);g_free(out);return 1;}g_free(out);
 if(resume&&*resume){id=g_strdup(resume);if(refresh())tell("Carrinho recuperado.");}
 else open_cart();
 return 1;
}
int64_t pdv_gui_run(void){gtk_main();g_free(id);g_free(cashier);g_free(state);g_object_unref(model);return 0;}
