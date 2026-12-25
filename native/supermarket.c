/* GTK3 presentation only. All persistence, stock and external-price rules are akdLang. */
#include <gtk/gtk.h>
#include <gio/gio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <locale.h>
#include <errno.h>
#include <sys/stat.h>
#include <glib/gstdio.h>

enum {SKU,EAN,NAME,CAT,BRAND,PACK,IMAGE,CREDIT,STOCK,PRICE,MINIMUM,REF,DATE,PLACE,STAMP,THUMB,STOCKTEXT,PRICETEXT,REFTEXT,N_COLS};
static GtkWidget *window,*search,*category,*low_only,*tree,*status,*spinner,*photo,*product,*detail,*stock_label,*ref_label,*credit_label,*qty,*reason,*price_entry,*ean_entry,*ref_btn,*stock_in,*stock_out,*set_price,*set_ean,*history_btn,*photo_btn,*kpi[4];
static GtkListStore *store;
static GtkTreeModelFilter *filter;
static gboolean loading;
static GSubprocess *active;
static gchar *active_sku;
static gint64 last_query;
static const char *cats[]={"Mercearia","Padaria","Hortifruti","Frios e laticínios","Açougue e congelados","Bebidas","Doces e snacks","Limpeza","Higiene e beleza","Bebê","Pet","Utilidades",NULL};
static const char css[]=
 "window{background:#f0f4f2;color:#18372c;font-family:Sans;font-size:13px;}"
 "headerbar{background:#143b31;color:#ffffff;border:0;box-shadow:none;padding:10px;}"
 "headerbar button{background:#245447;color:#fff;border:1px solid #508071;box-shadow:none;text-shadow:none;border-radius:9px;}"
 ".title{font-size:24px;font-weight:700;color:#18372c;}.subtitle{font-size:12px;color:#668478;}"
 ".card{background:#ffffff;border:1px solid #d9e6df;border-radius:14px;padding:13px;}"
 ".metric{font-size:23px;font-weight:700;color:#183d30;}.small{font-size:11px;color:#6d847a;font-weight:700;}"
 ".section{font-size:17px;font-weight:700;color:#183e33;}.muted{font-size:12px;color:#607d70;}"
 ".ref{background:#e1f2e9;border:1px solid #c2e1cf;border-radius:10px;padding:10px;color:#164f38;font-weight:600;}"
 "entry,spinbutton,combobox button{background:#f8fbfa;border:1px solid #caddd1;border-radius:8px;color:#18372c;}"
 "button{background:#edf4ef;border:1px solid #c9ddd0;border-radius:8px;color:#204638;font-weight:600;box-shadow:none;text-shadow:none;padding:6px 10px;}"
 "button:hover{background:#dceee2;}button.primary{background:#20774f;color:#fff;border:1px solid #20774f;}"
 "button.primary:hover{background:#196640;}button:disabled{color:#9cafa5;background:#eef2f0;}"
 "treeview{background:#ffffff;color:#203b31;}treeview:selected{background:#d0e9d9;color:#183e2e;}"
 "treeview header button{background:#edf4f0;border-radius:0;color:#557365;font-weight:700;}"
 "scrolledwindow{border:0;}"
 /* Explicit foreground and background so the system GTK dark theme cannot
    make the sector dropdown or the header unreadable. */
 "headerbar .title{color:#ffffff;font-size:20px;text-shadow:none;}"
 "headerbar .subtitle{color:#d4e9df;text-shadow:none;}"
 "combobox button{background-image:none;background-color:#f8fbfa;color:#18372c;}"
 "combobox button label,combobox button cellview,combobox button arrow{color:#18372c;}"
 "menu,combobox menu{background-image:none;background-color:#ffffff;color:#18372c;border:1px solid #caddd1;padding:4px;}"
 "menu menuitem{background-image:none;background-color:#ffffff;color:#18372c;border-radius:5px;text-shadow:none;padding:6px 10px;}"
 "menu menuitem label,menu menuitem cellview{color:#18372c;text-shadow:none;}"
 "menu menuitem:hover,menu menuitem:selected{background-color:#20774f;color:#ffffff;}"
 "menu menuitem:hover label,menu menuitem:hover cellview,menu menuitem:selected label,menu menuitem:selected cellview{color:#ffffff;}"
 "menu menuitem:disabled,menu menuitem:disabled label,menu menuitem:disabled cellview{color:#84958b;}"
 ".akd-form,.akd-form .dialog-vbox,.akd-form .dialog-action-box{background-image:none;background-color:#f0f4f2;color:#18372c;}"
 ".akd-form label{color:#18372c;}.akd-form label.small{color:#365e50;}"
 ".akd-form label.form-error{color:#9b2529;background-color:#fff1f1;border-radius:6px;padding:8px;}"
 ".akd-form entry,combobox entry{background-image:none;background-color:#ffffff;color:#18372c;caret-color:#18372c;}"
 ".akd-form headerbar label,.akd-form button.primary label{color:#ffffff;}"
 ".akd-form headerbar .subtitle{color:#d4e9df;}";

static GtkWidget *box(GtkOrientation o,int gap,const char *klass){GtkWidget*w=gtk_box_new(o,gap);if(klass)gtk_style_context_add_class(gtk_widget_get_style_context(w),klass);return w;}
static void add(GtkWidget*b,GtkWidget*w,gboolean expand){gtk_box_pack_start(GTK_BOX(b),w,expand,expand,0);}
static GtkWidget *label(const char*s,const char*k){GtkWidget*w=gtk_label_new(s);gtk_label_set_xalign(GTK_LABEL(w),0);gtk_label_set_line_wrap(GTK_LABEL(w),TRUE);if(k)gtk_style_context_add_class(gtk_widget_get_style_context(w),k);return w;}
static GtkWidget *button(const char*s,const char*k){GtkWidget*w=gtk_button_new_with_label(s);if(k)gtk_style_context_add_class(gtk_widget_get_style_context(w),k);return w;}
static void notice(const char*s){if(window)gtk_label_set_text(GTK_LABEL(status),s?s:"");}
static gchar *money(gint64 v){if(!v)return g_strdup("—");return g_strdup_printf("R$ %"G_GINT64_FORMAT",%02"G_GINT64_FORMAT,v/100,v%100);}
static gboolean safe_image(const char*s){if(!s||strlen(s)<5||strlen(s)>52||!g_str_has_suffix(s,".jpg"))return FALSE;for(size_t i=0;i<strlen(s)-4;i++)if(!g_ascii_isalnum(s[i])&&s[i]!='-')return FALSE;return TRUE;}
static GdkPixbuf *picture(const char*s,int size){
 gchar *p=g_build_filename("dados","imagens",safe_image(s)?s:"placeholder.jpg",NULL);
 GdkPixbuf *pix=gdk_pixbuf_new_from_file_at_scale(p,size,size,TRUE,NULL);g_free(p);
 if(!pix)pix=gdk_pixbuf_new_from_file_at_scale("dados/imagens/placeholder.jpg",size,size,TRUE,NULL);
 return pix;
}
static gboolean local(const gchar *const *argv,gchar **out){
 GError *e=NULL;gchar *err=NULL;*out=NULL;
 GSubprocess *p=g_subprocess_newv(argv,G_SUBPROCESS_FLAGS_STDOUT_PIPE|G_SUBPROCESS_FLAGS_STDERR_PIPE,&e);
 if(!p){*out=g_strdup("ERRO: não foi possível iniciar o serviço local.");g_clear_error(&e);return FALSE;}
 gboolean ok=g_subprocess_communicate_utf8(p,NULL,NULL,out,&err,&e)&&g_subprocess_get_successful(p);
 if(!*out||!**out){g_free(*out);*out=g_strdup("ERRO: serviço local não retornou resultado.");}
 g_strstrip(*out);g_free(err);g_clear_error(&e);g_object_unref(p);return ok;
}
static gboolean numeric(const char *s,gint64 *out){
 if(!s||!*s)return FALSE;
 for(const char*p=s;*p;p++)if(!g_ascii_isdigit(*p))return FALSE;
 char *end;errno=0;gint64 v=g_ascii_strtoll(s,&end,10);
 if(errno||*end||v<0)return FALSE;
 *out=v;return TRUE;
}
static gboolean amount_cents(const char*s,gint64*out){
 if(!s||!*s||strlen(s)>13)return FALSE;
 gint64 whole=0,frac=0;int nd=0,fd=0;gboolean sep=FALSE;
 for(const char*p=s;*p;p++){if(*p=='.'||*p==','){if(sep||!nd)return FALSE;sep=TRUE;continue;}
  if(!g_ascii_isdigit(*p))return FALSE;
  if(sep){if(++fd>2)return FALSE;frac=10*frac+(*p-'0');}
  else{if(++nd>7)return FALSE;whole=10*whole+(*p-'0');}
 }
 if(!nd||(sep&&!fd))return FALSE;
 if(fd==1)frac*=10;
 *out=whole*100+frac;return *out<=100000000;
}
static gboolean visible(GtkTreeModel*m,GtkTreeIter*i,gpointer d){
 (void)d;gchar *n=NULL,*s=NULL,*e=NULL,*c=NULL;gint qtyv=0,min=0;
 gtk_tree_model_get(m,i,NAME,&n,SKU,&s,EAN,&e,CAT,&c,STOCK,&qtyv,MINIMUM,&min,-1);
 gchar *cat=gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(category));
 const char*q=gtk_entry_get_text(GTK_ENTRY(search));
 gchar *fold=g_utf8_casefold(q,-1),*hay=g_strdup_printf("%s %s %s",n,s,e),*f=g_utf8_casefold(hay,-1);
 gboolean ok=(!cat||!strcmp(cat,"Todos os setores")||!strcmp(cat,c))&&(!gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(low_only))||qtyv<=min)&&strstr(f,fold)!=NULL;
 g_free(cat);g_free(fold);g_free(hay);g_free(f);g_free(n);g_free(s);g_free(e);g_free(c);return ok;
}
static gchar *selected(void){GtkTreeIter i;GtkTreeModel*m=NULL;gchar*s=NULL;if(gtk_tree_selection_get_selected(gtk_tree_view_get_selection(GTK_TREE_VIEW(tree)),&m,&i))gtk_tree_model_get(m,&i,SKU,&s,-1);return s;}
static void selection(GtkTreeSelection *sel,gpointer data){
 (void)data;if(loading)return;
 GtkTreeIter it;GtkTreeModel*m;gboolean ok=gtk_tree_selection_get_selected(sel,&m,&it);
 GtkWidget *controls[]={stock_in,stock_out,set_price,set_ean,history_btn,photo_btn};
 for(unsigned j=0;j<G_N_ELEMENTS(controls);j++)gtk_widget_set_sensitive(controls[j],ok);
 gtk_widget_set_sensitive(ref_btn,FALSE);
 if(!ok){gtk_image_clear(GTK_IMAGE(photo));gtk_label_set_text(GTK_LABEL(product),"Selecione um produto");gtk_label_set_text(GTK_LABEL(detail),"");gtk_label_set_text(GTK_LABEL(stock_label),"—");gtk_label_set_text(GTK_LABEL(ref_label),"Nenhuma referência selecionada.");gtk_label_set_text(GTK_LABEL(credit_label),"");gtk_entry_set_text(GTK_ENTRY(price_entry),"");gtk_entry_set_text(GTK_ENTRY(ean_entry),"");return;}
 gchar *s=NULL,*ean=NULL,*n=NULL,*cat=NULL,*brand=NULL,*pack=NULL,*im=NULL,*credit=NULL,*date=NULL,*place=NULL;
 gint stock=0,p=0,min=0,r=0;gint64 stamp=0;
 gtk_tree_model_get(m,&it,SKU,&s,EAN,&ean,NAME,&n,CAT,&cat,BRAND,&brand,PACK,&pack,IMAGE,&im,CREDIT,&credit,STOCK,&stock,PRICE,&p,MINIMUM,&min,REF,&r,DATE,&date,PLACE,&place,STAMP,&stamp,-1);
 gtk_label_set_text(GTK_LABEL(product),n);gchar *meta=g_strdup_printf("%s  •  %s\n%s  •  SKU %s",cat,brand,pack,s);
 gtk_label_set_text(GTK_LABEL(detail),meta);g_free(meta);gtk_label_set_text(GTK_LABEL(credit_label),credit);
 GdkPixbuf *pix=picture(im,140);if(pix){gtk_image_set_from_pixbuf(GTK_IMAGE(photo),pix);g_object_unref(pix);}
 gchar *v=g_strdup_printf("%d unidades  •  mínimo %d%s",stock,min,stock<=min?"  •  REPOSIÇÃO":"");gtk_label_set_text(GTK_LABEL(stock_label),v);g_free(v);
 gchar *pstr=p?g_strdup_printf("%d,%02d",p/100,p%100):g_strdup("");gtk_entry_set_text(GTK_ENTRY(price_entry),pstr);g_free(pstr);
 gtk_entry_set_text(GTK_ENTRY(ean_entry),ean);
 if(r>0){gchar *rs=money(r);GDateTime *t=g_date_time_new_from_unix_local(stamp);gchar *ts=t?g_date_time_format(t,"%d/%m/%Y %H:%M"):g_strdup("—");
  v=g_strdup_printf("%s  •  Referência externa\nObservado em %s\n%s\nConsultado: %s\nNão é preço de venda.",rs,date,place,ts);
  gtk_label_set_text(GTK_LABEL(ref_label),v);g_free(v);g_free(rs);g_free(ts);if(t)g_date_time_unref(t);
 }else gtk_label_set_text(GTK_LABEL(ref_label),*ean?"Sem referência externa. Consulte a API.":"Sem EAN: associe o código de barras real.");
 gtk_widget_set_sensitive(ref_btn,*ean&&!active);
 g_free(s);g_free(ean);g_free(n);g_free(cat);g_free(brand);g_free(pack);g_free(im);g_free(credit);g_free(date);g_free(place);
}
static gboolean read_row(const char*line,gchar***fields,gint64 *stock,gint64 *price,gint64 *min,gint64*ref,gint64*stamp){
 gchar **v=g_strsplit(line,"\t",-1);
 if(g_strv_length(v)!=15||!safe_image(v[6])||!numeric(v[8],stock)||!numeric(v[9],price)||!numeric(v[10],min)||!numeric(v[11],ref)||!numeric(v[14],stamp)||*stock>1000000||*price>100000000||*min>1000000||*ref>100000000){g_strfreev(v);return FALSE;}
 *fields=v;return TRUE;
}
static gboolean option_present(GPtrArray *a,const char *value){
 for(guint i=0;i<a->len;i++)if(!strcmp(g_ptr_array_index(a,i),value))return TRUE;
 return FALSE;
}
static gint option_compare(gconstpointer a,gconstpointer b){
 return g_utf8_collate(*(const gchar*const*)a,*(const gchar*const*)b);
}
static void option_add(GPtrArray*a,const char*value){
 if(value&&*value&&!option_present(a,value))g_ptr_array_add(a,g_strdup(value));
}
static GPtrArray *catalog_options(GtkTreeModel*m,int column,const char*const*defaults){
 GPtrArray*a=g_ptr_array_new_with_free_func(g_free);
 if(defaults)for(int j=0;defaults[j];j++)option_add(a,defaults[j]);
 GtkTreeIter it;gboolean valid=gtk_tree_model_get_iter_first(m,&it);
 while(valid){gchar*v=NULL;gtk_tree_model_get(m,&it,column,&v,-1);option_add(a,v);g_free(v);valid=gtk_tree_model_iter_next(m,&it);}
 g_ptr_array_sort(a,option_compare);return a;
}
static void refresh_categories(void){
 gchar*old=gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(category));
 GPtrArray*a=catalog_options(GTK_TREE_MODEL(store),CAT,cats);
 gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(category));
 gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(category),"Todos os setores");
 int selected_index=0;
 for(guint j=0;j<a->len;j++){
  const char*v=g_ptr_array_index(a,j);
  if(!strcmp(v,"Todos os setores"))continue;
  gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(category),v);
  if(old&&!strcmp(old,v))selected_index=gtk_tree_model_iter_n_children(gtk_combo_box_get_model(GTK_COMBO_BOX(category)),NULL)-1;
 }
 gtk_combo_box_set_active(GTK_COMBO_BOX(category),selected_index);
 g_free(old);g_ptr_array_unref(a);
}
static gboolean refresh(const char *preferred){
 const char*args[]={"./supermarket-worker","list",NULL};gchar*out=NULL;
 if(!local(args,&out)||!g_str_has_prefix(out,"AKDSTORE1")){notice(out);g_free(out);return FALSE;}
 gchar **lines=g_strsplit(out,"\n",-1);g_free(out);gint count=0,low=0;gint64 units=0,value=0;loading=TRUE;gtk_list_store_clear(store);
 for(int j=1;lines[j]&&*lines[j];j++){
  gchar **v=NULL;gint64 st,pr,mn,rf,ts;if(!read_row(lines[j],&v,&st,&pr,&mn,&rf,&ts))continue;
  GdkPixbuf *pix=picture(v[6],44);gchar *sp=g_strdup_printf("%"G_GINT64_FORMAT,st),*pp=money(pr),*rp=money(rf);
  GtkTreeIter i;gtk_list_store_append(store,&i);
  gtk_list_store_set(store,&i,SKU,v[0],EAN,v[1],NAME,v[2],CAT,v[3],BRAND,v[4],PACK,v[5],IMAGE,v[6],CREDIT,v[7],STOCK,(gint)st,PRICE,(gint)pr,MINIMUM,(gint)mn,REF,(gint)rf,DATE,v[12],PLACE,v[13],STAMP,ts,THUMB,pix,STOCKTEXT,sp,PRICETEXT,pp,REFTEXT,rp,-1);
  if(pix)g_object_unref(pix);
  g_free(sp);g_free(pp);g_free(rp);count++;units+=st;value+=st*pr;low+=st<=mn;g_strfreev(v);
 }
 g_strfreev(lines);refresh_categories();loading=FALSE;
 gchar *vals[]={g_strdup_printf("%d",count),g_strdup_printf("%"G_GINT64_FORMAT,units),g_strdup_printf("%d",low),money(value)};
 for(int j=0;j<4;j++){gtk_label_set_text(GTK_LABEL(kpi[j]),vals[j]);g_free(vals[j]);}
 gtk_tree_model_filter_refilter(filter);GtkTreeModel*m=GTK_TREE_MODEL(filter);GtkTreeIter i;gboolean valid=gtk_tree_model_get_iter_first(m,&i),found=FALSE;
 while(valid&&preferred){gchar*s=NULL;gtk_tree_model_get(m,&i,SKU,&s,-1);found=!strcmp(s,preferred);g_free(s);if(found)break;valid=gtk_tree_model_iter_next(m,&i);}
 if(!found)valid=gtk_tree_model_get_iter_first(m,&i);
 if(valid){GtkTreePath*p=gtk_tree_model_get_path(m,&i);gtk_tree_view_set_cursor(GTK_TREE_VIEW(tree),p,NULL,FALSE);gtk_tree_path_free(p);}
 selection(gtk_tree_view_get_selection(GTK_TREE_VIEW(tree)),NULL);return TRUE;
}
static void refresh_clicked(GtkButton*b,gpointer d){
 (void)b;(void)d;gchar*s=selected();if(refresh(s))notice("Estoque atualizado do SQLite compartilhado.");g_free(s);
}
static void search_changed(GtkWidget*w,gpointer d){
 (void)w;(void)d;if(loading)return;gtk_tree_model_filter_refilter(filter);
 GtkTreeSelection*sel=gtk_tree_view_get_selection(GTK_TREE_VIEW(tree));GtkTreeIter it;
 if(!gtk_tree_selection_get_selected(sel,NULL,&it)&&gtk_tree_model_get_iter_first(GTK_TREE_MODEL(filter),&it))gtk_tree_selection_select_iter(sel,&it);
 selection(sel,NULL);
}
static void mutate(const gchar *const *args,const char*sku){
 gchar*out=NULL;gboolean ok=local(args,&out);if(!ok||refresh(sku))notice(out);g_free(out);
}
static void move(GtkButton*b,gpointer d){
 (void)b;gchar *s=selected();if(!s)return;char q[32];g_snprintf(q,sizeof(q),"%d",gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(qty)));
 const gchar *args[]={"./supermarket-worker","move",s,d?"out":"in",q,gtk_entry_get_text(GTK_ENTRY(reason)),NULL};mutate(args,s);g_free(s);
}
static void save_price(GtkButton*b,gpointer d){
 (void)b;(void)d;gchar*s=selected();if(!s)return;gint64 cents;
 if(!amount_cents(gtk_entry_get_text(GTK_ENTRY(price_entry)),&cents)){notice("Preço inválido: use R$ sem símbolo, por exemplo 12,99.");g_free(s);return;}
 char c[32];g_snprintf(c,sizeof(c),"%"G_GINT64_FORMAT,cents);const gchar*args[]={"./supermarket-worker","price",s,c,NULL};mutate(args,s);g_free(s);
}
static void associate(GtkButton*b,gpointer d){
 (void)b;(void)d;gchar*s=selected();if(!s)return;const char*e=gtk_entry_get_text(GTK_ENTRY(ean_entry));
 const gchar*args[]={"./supermarket-worker","ean",s,e,NULL};mutate(args,s);g_free(s);
}
static void photo_choose(GtkButton*b,gpointer d){
 (void)b;(void)d;gchar*sku=selected();if(!sku)return;
 GtkWidget*dlg=gtk_file_chooser_dialog_new("Escolher foto do produto",GTK_WINDOW(window),GTK_FILE_CHOOSER_ACTION_OPEN,"Cancelar",GTK_RESPONSE_CANCEL,"Abrir",GTK_RESPONSE_ACCEPT,NULL);
 GtkFileFilter*ff=gtk_file_filter_new();gtk_file_filter_set_name(ff,"Imagens PNG e JPEG");gtk_file_filter_add_mime_type(ff,"image/jpeg");gtk_file_filter_add_mime_type(ff,"image/png");gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dlg),ff);
 if(gtk_dialog_run(GTK_DIALOG(dlg))==GTK_RESPONSE_ACCEPT){
  gchar*path=gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
  GStatBuf st;int w=0,h=0;
  GdkPixbufFormat*fmt=NULL;gchar *name=NULL;
  if(path&&g_stat(path,&st)==0&&S_ISREG(st.st_mode)&&st.st_size>0&&st.st_size<=16000000)fmt=gdk_pixbuf_get_file_info(path,&w,&h);
  if(fmt)name=gdk_pixbuf_format_get_name(fmt);
  if(!name||(strcmp(name,"jpeg")&&strcmp(name,"png"))||w<=0||h<=0||(gint64)w*h>12000000){
   notice("Imagem inválida: escolha PNG/JPEG até 16 MB e 12 megapixels.");
  }else{
   GError*e=NULL;GdkPixbuf*pix=gdk_pixbuf_new_from_file_at_scale(path,480,480,TRUE,&e);
   if(!pix){notice("Não foi possível decodificar a imagem.");g_clear_error(&e);}
   else{
    gchar*uuid=g_uuid_string_random();gchar*file=g_strdup_printf("local-%s.jpg",uuid);g_free(uuid);
    gchar*dst=g_build_filename("dados","imagens",file,NULL);
    GdkPixbuf*rgb=gdk_pixbuf_new(GDK_COLORSPACE_RGB,FALSE,8,gdk_pixbuf_get_width(pix),gdk_pixbuf_get_height(pix));gdk_pixbuf_fill(rgb,0xffffffff);
    gdk_pixbuf_composite(pix,rgb,0,0,gdk_pixbuf_get_width(pix),gdk_pixbuf_get_height(pix),0,0,1,1,GDK_INTERP_NEAREST,255);
    if(gdk_pixbuf_save(rgb,dst,"jpeg",&e,"quality","90",NULL)){
     const gchar*args[]={"./supermarket-worker","photo",sku,file,NULL};gchar*out=NULL;
     if(local(args,&out)){if(refresh(sku))notice(out);}else{g_unlink(dst);notice(out);}
     g_free(out);
    }else{g_unlink(dst);notice("Falha ao gravar a imagem local.");g_clear_error(&e);}
    g_object_unref(pix);g_object_unref(rgb);g_free(dst);g_free(file);
   }
  }
  g_free(name);g_free(path);
 }
 gtk_widget_destroy(dlg);g_free(sku);
}
static void reference_done(GObject*o,GAsyncResult*r,gpointer d){
 (void)d;gchar*out=NULL,*err=NULL;GError*e=NULL;
 gboolean ok=g_subprocess_communicate_utf8_finish(G_SUBPROCESS(o),r,&out,&err,&e)&&g_subprocess_get_successful(G_SUBPROCESS(o));
 g_clear_object(&active);gchar*queried=g_steal_pointer(&active_sku);
 if(window){gtk_spinner_stop(GTK_SPINNER(spinner));gchar*s=selected();gboolean refreshed=refresh(s);g_free(s);if(refreshed){if(out&&*out)g_strstrip(out);gchar*msg=g_strdup_printf("SKU %s • %s",queried?queried:"—",out&&*out?out:ok?"Consulta concluída.":"Consulta sem resposta válida; estoque preservado.");notice(msg);g_free(msg);}}
 g_free(queried);
 g_free(out);g_free(err);g_clear_error(&e);
}
static void reference(GtkButton*b,gpointer d){
 (void)b;(void)d;if(active)return;
 if(last_query&&g_get_monotonic_time()-last_query<5000000){notice("Aguarde alguns segundos entre consultas externas.");return;}
 active_sku=selected();if(!active_sku)return;
 const gchar*args[]={"./supermarket-worker","ref",active_sku,NULL};GError*e=NULL;
 active=g_subprocess_newv(args,G_SUBPROCESS_FLAGS_STDOUT_PIPE|G_SUBPROCESS_FLAGS_STDERR_PIPE,&e);
 if(!active){g_clear_pointer(&active_sku,g_free);g_clear_error(&e);notice("Falha ao iniciar consulta.");return;}
 last_query=g_get_monotonic_time();gtk_widget_set_sensitive(ref_btn,FALSE);gtk_spinner_start(GTK_SPINNER(spinner));notice("Consultando Open Prices via HTTPS…");
 g_subprocess_communicate_utf8_async(active,NULL,NULL,reference_done,NULL);
}
static gchar *history_text(const char*out){
 gchar **lines=g_strsplit(out,"\n",-1);GString*t=g_string_new("QUANTIDADE     DATA/HORA                  MOTIVO\n\n");
 int rows=0;
 for(int i=1;lines[i];i++){gchar **v=g_strsplit(lines[i],"\t",3);if(g_strv_length(v)==3){g_string_append_printf(t,"%s%s     %s     %s\n",v[0][0]=='-'?"":"+",v[0],v[1],v[2]);rows++;}g_strfreev(v);}
 if(!rows)g_string_append(t,"Nenhuma movimentação realizada.");
 g_strfreev(lines);return g_string_free(t,FALSE);
}
static void history(GtkButton*b,gpointer d){
 (void)b;(void)d;gchar*s=selected();if(!s)return;const gchar*args[]={"./supermarket-worker","history",s,NULL};gchar*out=NULL;
 if(!local(args,&out)||!g_str_has_prefix(out,"AKDHIST1")){notice(out);g_free(out);g_free(s);return;}
 GtkWidget*dialog=gtk_dialog_new_with_buttons("Histórico de movimentos",GTK_WINDOW(window),GTK_DIALOG_MODAL,"Fechar",GTK_RESPONSE_CLOSE,NULL);
 gtk_window_set_default_size(GTK_WINDOW(dialog),660,390);GtkWidget*area=gtk_dialog_get_content_area(GTK_DIALOG(dialog));gtk_container_set_border_width(GTK_CONTAINER(area),14);
 GtkWidget*sc=gtk_scrolled_window_new(NULL,NULL);add(area,sc,TRUE);GtkWidget*tv=gtk_text_view_new();gtk_text_view_set_editable(GTK_TEXT_VIEW(tv),FALSE);gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(tv),FALSE);gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(tv),GTK_WRAP_WORD_CHAR);gtk_container_add(GTK_CONTAINER(sc),tv);
 gchar *text=history_text(out);
 gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(tv)),text,-1);
 g_free(text);g_free(out);g_free(s);gtk_widget_show_all(dialog);gtk_dialog_run(GTK_DIALOG(dialog));gtk_widget_destroy(dialog);
}
static const char *brand_defaults[]={"Genérico","Não informada",NULL};
static const char *pack_defaults[]={"unidade","unidade / embalagem","pacote","caixa","pote","lata","garrafa","sachê","bandeja","kg","100 g","250 g","500 g","1 kg","200 ml","350 ml","500 ml","1 L","2 L",NULL};
static GtkWidget *form_combo(int column,const char*const*defaults,const char*initial,int max_length){
 GtkWidget*w=column==CAT?gtk_combo_box_text_new():gtk_combo_box_text_new_with_entry();
 GPtrArray*a;
 if(column==CAT){a=g_ptr_array_new_with_free_func(g_free);for(int j=0;cats[j];j++)option_add(a,cats[j]);}
 else a=catalog_options(GTK_TREE_MODEL(store),column,defaults);
 int selected_index=0;
 for(guint j=0;j<a->len;j++){const char*v=g_ptr_array_index(a,j);gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(w),v);if(!strcmp(v,initial))selected_index=(int)j;}
 if(column!=CAT){GtkWidget*entry=gtk_bin_get_child(GTK_BIN(w));gtk_entry_set_max_length(GTK_ENTRY(entry),max_length);}
 gtk_combo_box_set_active(GTK_COMBO_BOX(w),selected_index);g_ptr_array_unref(a);return w;
}
static gchar *form_value(GtkWidget*w){
 if(GTK_IS_ENTRY(w))return g_strdup(gtk_entry_get_text(GTK_ENTRY(w)));
 if(gtk_combo_box_get_has_entry(GTK_COMBO_BOX(w)))return g_strdup(gtk_entry_get_text(GTK_ENTRY(gtk_bin_get_child(GTK_BIN(w)))));
 gchar*v=gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(w));return v?v:g_strdup("");
}
static void new_product(GtkButton*b,gpointer d){
 (void)b;(void)d;GtkWidget*dialog=gtk_dialog_new_with_buttons("Cadastrar produto",GTK_WINDOW(window),GTK_DIALOG_MODAL|GTK_DIALOG_DESTROY_WITH_PARENT,"Cancelar",GTK_RESPONSE_CANCEL,"Cadastrar",GTK_RESPONSE_ACCEPT,NULL);
 gtk_style_context_add_class(gtk_widget_get_style_context(dialog),"akd-form");
 gtk_window_set_default_size(GTK_WINDOW(dialog),570,-1);
 gtk_dialog_set_default_response(GTK_DIALOG(dialog),GTK_RESPONSE_ACCEPT);
 GtkWidget*submit=gtk_dialog_get_widget_for_response(GTK_DIALOG(dialog),GTK_RESPONSE_ACCEPT);gtk_style_context_add_class(gtk_widget_get_style_context(submit),"primary");
 GtkWidget*a=gtk_dialog_get_content_area(GTK_DIALOG(dialog));gtk_container_set_border_width(GTK_CONTAINER(a),20);
 add(a,label("Preencha os dados do produto. O EAN é opcional.","muted"),FALSE);
 GtkWidget*grid=gtk_grid_new();gtk_grid_set_row_spacing(GTK_GRID(grid),10);gtk_grid_set_column_spacing(GTK_GRID(grid),14);add(a,grid,TRUE);
 const char*names[]={"SKU (letras maiúsculas/números)","EAN (opcional)","Nome do produto","Setor","Marca","Embalagem"};
 gchar*sector=gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(category));if(!sector)sector=g_strdup("Mercearia");
 GtkWidget*fields[6];for(int i=0;i<6;i++){
  GtkWidget*l=label(names[i],"small");gtk_grid_attach(GTK_GRID(grid),l,0,i,1,1);
  if(i<3){fields[i]=gtk_entry_new();gtk_entry_set_max_length(GTK_ENTRY(fields[i]),i==0?24:i==1?14:120);gtk_entry_set_activates_default(GTK_ENTRY(fields[i]),TRUE);}
  else if(i==3)fields[i]=form_combo(CAT,cats,sector,60);
  else if(i==4)fields[i]=form_combo(BRAND,brand_defaults,"Genérico",100);
  else fields[i]=form_combo(PACK,pack_defaults,"unidade",60);
  gtk_widget_set_hexpand(fields[i],TRUE);gtk_widget_set_size_request(fields[i],320,-1);gtk_grid_attach(GTK_GRID(grid),fields[i],1,i,1,1);gtk_label_set_mnemonic_widget(GTK_LABEL(l),fields[i]);
 }
 g_free(sector);
 add(a,label("Marca e embalagem: selecione uma opção ou digite uma nova. O setor deve ser um dos oficiais.","muted"),FALSE);
 GtkWidget*error=label("","form-error");add(a,error,FALSE);
 gtk_widget_show_all(dialog);gtk_widget_hide(error);gtk_widget_grab_focus(fields[0]);
 while(gtk_dialog_run(GTK_DIALOG(dialog))==GTK_RESPONSE_ACCEPT){
  gchar*v[6];for(int i=0;i<6;i++)v[i]=form_value(fields[i]);
  const gchar*args[]={"./supermarket-worker","add",v[0],v[1],v[2],v[3],v[4],v[5],NULL};gchar*out=NULL;
  gboolean ok=local(args,&out);
  if(ok){
   // A gravação já foi concluída; mostrar o novo SKU mesmo se o filtro anterior o ocultava.
   loading=TRUE;gtk_entry_set_text(GTK_ENTRY(search),"");gtk_combo_box_set_active(GTK_COMBO_BOX(category),0);gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(low_only),FALSE);loading=FALSE;
   if(refresh(v[0]))notice(out);
  }else{gtk_label_set_text(GTK_LABEL(error),out);gtk_widget_show(error);}
  g_free(out);for(int i=0;i<6;i++)g_free(v[i]);if(ok)break;
 }
 gtk_widget_destroy(dialog);
}
static void closed(GtkWidget*w,gpointer d){(void)w;(void)d;window=NULL;if(active)g_subprocess_force_exit(active);gtk_main_quit();}
static void text_col(const char*title,int field,int width,gboolean expand){
 GtkCellRenderer*r=gtk_cell_renderer_text_new();g_object_set(r,"ellipsize",PANGO_ELLIPSIZE_END,NULL);
 GtkTreeViewColumn*c=gtk_tree_view_column_new_with_attributes(title,r,"text",field,NULL);
 gtk_tree_view_column_set_min_width(c,width);gtk_tree_view_column_set_expand(c,expand);gtk_tree_view_column_set_resizable(c,TRUE);gtk_tree_view_append_column(GTK_TREE_VIEW(tree),c);
}
int64_t gui_open(void){
 umask(0077);
 if(!gtk_init_check(NULL,NULL))return 0;
 setlocale(LC_NUMERIC,"C");
 GtkCssProvider*provider=gtk_css_provider_new();GError*e=NULL;
 if(!gtk_css_provider_load_from_data(provider,css,-1,&e)){g_warning("CSS: %s",e->message);g_clear_error(&e);}
 gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),GTK_STYLE_PROVIDER(provider),GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);g_object_unref(provider);
 window=gtk_window_new(GTK_WINDOW_TOPLEVEL);gtk_window_set_default_size(GTK_WINDOW(window),1320,840);gtk_widget_set_size_request(window,980,700);gtk_window_set_position(GTK_WINDOW(window),GTK_WIN_POS_CENTER);g_signal_connect(window,"destroy",G_CALLBACK(closed),NULL);
 GtkWidget*h=gtk_header_bar_new();gtk_header_bar_set_title(GTK_HEADER_BAR(h),"SuperMarketAKD");gtk_header_bar_set_subtitle(GTK_HEADER_BAR(h),"Gestão de estoque • akdLang / GTK3");gtk_header_bar_set_show_close_button(GTK_HEADER_BAR(h),TRUE);gtk_window_set_titlebar(GTK_WINDOW(window),h);
 GtkWidget*new=button("+ Cadastrar produto","primary");gtk_header_bar_pack_end(GTK_HEADER_BAR(h),new);g_signal_connect(new,"clicked",G_CALLBACK(new_product),NULL);
 GtkWidget*reload=button("Atualizar estoque",NULL);gtk_header_bar_pack_start(GTK_HEADER_BAR(h),reload);g_signal_connect(reload,"clicked",G_CALLBACK(refresh_clicked),NULL);
 GtkWidget*root=box(GTK_ORIENTATION_VERTICAL,10,NULL);gtk_container_set_border_width(GTK_CONTAINER(root),16);gtk_container_add(GTK_CONTAINER(window),root);
 add(root,label("Visão geral do supermercado","title"),FALSE);add(root,label("Catálogo local, controle de saldo e referências de preços independentes.","subtitle"),FALSE);
 GtkWidget*metrics=box(GTK_ORIENTATION_HORIZONTAL,10,NULL);add(root,metrics,FALSE);
 const char*names[]={"PRODUTOS","UNIDADES EM ESTOQUE","ABAIXO DO MÍNIMO / NO MÍNIMO","VALOR A PREÇO DE VENDA"};
 for(int j=0;j<4;j++){GtkWidget*c=box(GTK_ORIENTATION_VERTICAL,4,"card");add(metrics,c,TRUE);add(c,label(names[j],"small"),FALSE);kpi[j]=label("—","metric");add(c,kpi[j],FALSE);}
 GtkWidget*body=box(GTK_ORIENTATION_HORIZONTAL,12,NULL);add(root,body,TRUE);
 GtkWidget*catalog=box(GTK_ORIENTATION_VERTICAL,8,"card");add(body,catalog,TRUE);
 GtkWidget*filters=box(GTK_ORIENTATION_HORIZONTAL,8,NULL);add(catalog,filters,FALSE);
 search=gtk_search_entry_new();gtk_entry_set_placeholder_text(GTK_ENTRY(search),"Nome, SKU ou EAN…");add(filters,search,TRUE);
 category=gtk_combo_box_text_new();gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(category),"Todos os setores");for(int j=0;cats[j];j++)gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(category),cats[j]);gtk_combo_box_set_active(GTK_COMBO_BOX(category),0);add(filters,category,FALSE);
 low_only=gtk_check_button_new_with_label("Reposição");add(filters,low_only,FALSE);
 store=gtk_list_store_new(N_COLS,G_TYPE_STRING,G_TYPE_STRING,G_TYPE_STRING,G_TYPE_STRING,G_TYPE_STRING,G_TYPE_STRING,G_TYPE_STRING,G_TYPE_STRING,G_TYPE_INT,G_TYPE_INT,G_TYPE_INT,G_TYPE_INT,G_TYPE_STRING,G_TYPE_STRING,G_TYPE_INT64,GDK_TYPE_PIXBUF,G_TYPE_STRING,G_TYPE_STRING,G_TYPE_STRING);
 filter=GTK_TREE_MODEL_FILTER(gtk_tree_model_filter_new(GTK_TREE_MODEL(store),NULL));gtk_tree_model_filter_set_visible_func(filter,visible,NULL,NULL);
 tree=gtk_tree_view_new_with_model(GTK_TREE_MODEL(filter));gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(tree),TRUE);gtk_tree_view_set_enable_search(GTK_TREE_VIEW(tree),FALSE);
 GtkCellRenderer*thumb=gtk_cell_renderer_pixbuf_new();gtk_tree_view_append_column(GTK_TREE_VIEW(tree),gtk_tree_view_column_new_with_attributes("",thumb,"pixbuf",THUMB,NULL));
 text_col("Produto",NAME,175,TRUE);text_col("Setor",CAT,100,FALSE);text_col("Saldo",STOCKTEXT,62,FALSE);text_col("Venda",PRICETEXT,83,FALSE);text_col("Referência",REFTEXT,85,FALSE);
 GtkWidget*sc=gtk_scrolled_window_new(NULL,NULL);gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sc),GTK_POLICY_AUTOMATIC,GTK_POLICY_AUTOMATIC);gtk_container_add(GTK_CONTAINER(sc),tree);add(catalog,sc,TRUE);
 add(catalog,label("Venda = preço cadastrado pela loja • Referência = observação externa, pode estar desatualizada.","muted"),FALSE);
 GtkWidget*side_scroll=gtk_scrolled_window_new(NULL,NULL);gtk_widget_set_size_request(side_scroll,355,-1);gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(side_scroll),GTK_POLICY_NEVER,GTK_POLICY_AUTOMATIC);add(body,side_scroll,FALSE);
 GtkWidget*side=box(GTK_ORIENTATION_VERTICAL,8,"card");gtk_container_add(GTK_CONTAINER(side_scroll),side);
 photo=gtk_image_new();gtk_widget_set_size_request(photo,140,140);add(side,photo,FALSE);credit_label=label("","muted");add(side,credit_label,FALSE);photo_btn=button("Alterar foto local",NULL);add(side,photo_btn,FALSE);g_signal_connect(photo_btn,"clicked",G_CALLBACK(photo_choose),NULL);
 product=label("Selecione um produto","section");add(side,product,FALSE);detail=label("","muted");add(side,detail,FALSE);stock_label=label("—","section");add(side,stock_label,FALSE);
 add(side,label("Movimentação de estoque","small"),FALSE);qty=gtk_spin_button_new_with_range(1,1000000,1);gtk_spin_button_set_numeric(GTK_SPIN_BUTTON(qty),TRUE);add(side,qty,FALSE);
 reason=gtk_entry_new();gtk_entry_set_max_length(GTK_ENTRY(reason),100);gtk_entry_set_placeholder_text(GTK_ENTRY(reason),"Motivo (ex.: venda, compra)");gtk_entry_set_text(GTK_ENTRY(reason),"Reposição / venda");add(side,reason,FALSE);
 GtkWidget*mv=box(GTK_ORIENTATION_HORIZONTAL,6,NULL);add(side,mv,FALSE);stock_in=button("+ Entrada","primary");stock_out=button("− Saída",NULL);add(mv,stock_in,TRUE);add(mv,stock_out,TRUE);g_signal_connect(stock_in,"clicked",G_CALLBACK(move),NULL);g_signal_connect(stock_out,"clicked",G_CALLBACK(move),GINT_TO_POINTER(1));
 history_btn=button("Histórico de movimentos",NULL);add(side,history_btn,FALSE);g_signal_connect(history_btn,"clicked",G_CALLBACK(history),NULL);
 add(side,label("Preço de venda local (R$)","small"),FALSE);GtkWidget*pr=box(GTK_ORIENTATION_HORIZONTAL,6,NULL);add(side,pr,FALSE);price_entry=gtk_entry_new();gtk_entry_set_max_length(GTK_ENTRY(price_entry),13);add(pr,price_entry,TRUE);set_price=button("Salvar",NULL);add(pr,set_price,FALSE);g_signal_connect(set_price,"clicked",G_CALLBACK(save_price),NULL);
 add(side,label("Código de barras / EAN","small"),FALSE);GtkWidget*ea=box(GTK_ORIENTATION_HORIZONTAL,6,NULL);add(side,ea,FALSE);ean_entry=gtk_entry_new();gtk_entry_set_max_length(GTK_ENTRY(ean_entry),14);add(ea,ean_entry,TRUE);set_ean=button("Associar",NULL);add(ea,set_ean,FALSE);g_signal_connect(set_ean,"clicked",G_CALLBACK(associate),NULL);
 ref_label=label("Sem referência externa.","ref");add(side,ref_label,FALSE);ref_btn=button("Consultar preço externo","primary");add(side,ref_btn,FALSE);g_signal_connect(ref_btn,"clicked",G_CALLBACK(reference),NULL);
 add(side,label("Fonte: Open Prices / Open Food Facts. Observações colaborativas, não cotações em tempo real.","muted"),FALSE);
 GtkWidget*foot=box(GTK_ORIENTATION_HORIZONTAL,8,NULL);add(root,foot,FALSE);spinner=gtk_spinner_new();add(foot,spinner,FALSE);status=label("Inicializando…","muted");add(foot,status,TRUE);
 g_signal_connect(gtk_tree_view_get_selection(GTK_TREE_VIEW(tree)),"changed",G_CALLBACK(selection),NULL);g_signal_connect(search,"search-changed",G_CALLBACK(search_changed),NULL);g_signal_connect(category,"changed",G_CALLBACK(search_changed),NULL);g_signal_connect(low_only,"toggled",G_CALLBACK(search_changed),NULL);
 gtk_widget_show_all(window);const gchar*args[]={"./supermarket-worker","init",NULL};gchar*out=NULL;
 if(local(args,&out)){if(refresh(NULL))notice("SQLite local • catálogo pronto • preços externos sob demanda");}else notice(out);
 g_free(out);selection(gtk_tree_view_get_selection(GTK_TREE_VIEW(tree)),NULL);return 1;
}
int64_t gui_run(void){gtk_main();return 0;}
