#include "gtk/gtk.h"
#include <adwaita.h>

static void on_stack_visible_child_changed (GtkWidget *stack, gpointer data);
static void on_text_input_apply (GtkWidget *text_input, gpointer data);
GtkWidget *content_new (const char* channel_id);
GtkWidget *sidebar_new ();

GtkWidget *view;
GtkWidget *stack;
GList *page_list;

static void on_stack_visible_child_changed (GtkWidget *stack, gpointer data)
{
  g_print("%s\n",gtk_stack_get_visible_child_name(GTK_STACK(stack)));
  adw_overlay_split_view_set_content(ADW_OVERLAY_SPLIT_VIEW(view), content_new("123"));
}

static void on_text_input_apply (GtkWidget *text_input, gpointer data){
  g_print("%s\n",gtk_editable_get_text(GTK_EDITABLE(text_input)));
  gtk_editable_set_text(GTK_EDITABLE(text_input), "");
}

GtkWidget *content_new (const char* channel_id){
  GtkWidget *text_view = gtk_text_view_new ();
  gtk_text_view_set_editable (GTK_TEXT_VIEW(text_view), false);
  gtk_text_view_set_left_margin (GTK_TEXT_VIEW(text_view), 30);
  gtk_text_view_set_top_margin (GTK_TEXT_VIEW(text_view), 30);
  gtk_text_view_set_right_margin (GTK_TEXT_VIEW(text_view), 30);
  gtk_text_view_set_bottom_margin (GTK_TEXT_VIEW(text_view), 30);
  gtk_text_view_set_monospace (GTK_TEXT_VIEW(text_view), true);
  GtkTextBuffer *view_buffer = gtk_text_view_get_buffer (GTK_TEXT_VIEW (text_view));
  gtk_text_buffer_set_text (view_buffer, "[24/12/10-10:04:31] borecole : helllo", -1);

  GtkWidget *text_input = adw_entry_row_new ();
  adw_entry_row_set_show_apply_button(ADW_ENTRY_ROW(text_input), true);
  adw_preferences_row_set_title(ADW_PREFERENCES_ROW(text_input), "Type what you want to say....");
  g_signal_connect(text_input, "apply", G_CALLBACK(on_text_input_apply), text_input);
  
  GtkWidget *content_toolbar_view = adw_toolbar_view_new ();
  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW(content_toolbar_view), text_view);
  adw_toolbar_view_add_bottom_bar (ADW_TOOLBAR_VIEW(content_toolbar_view), text_input);
  
  GtkWidget *content = adw_toolbar_view_new ();
  GtkWidget *content_layout_slot = adw_layout_slot_new ("content");
  GtkWidget *content_header_bar = adw_header_bar_new ();
  adw_header_bar_set_title_widget(ADW_HEADER_BAR(content_header_bar), gtk_label_new(channel_id));
  adw_header_bar_set_show_title (ADW_HEADER_BAR (content_header_bar), true);
  adw_header_bar_set_show_end_title_buttons (ADW_HEADER_BAR (content_header_bar), true);
  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (content), content_layout_slot);
  adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (content), content_header_bar);
  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW(content), content_toolbar_view);
  return content;
}

GtkWidget *sidebar_new(){ 
  GtkWidget *stack_sidebar = gtk_stack_sidebar_new ();
  gtk_stack_sidebar_set_stack (GTK_STACK_SIDEBAR (stack_sidebar), GTK_STACK (stack));

  GtkWidget *sidebar = adw_toolbar_view_new ();
  GtkWidget *sidebar_layout_slot = adw_layout_slot_new("sidebar");
  GtkWidget *sidebar_header_bar = adw_header_bar_new ();
  adw_header_bar_set_show_title (ADW_HEADER_BAR (sidebar_header_bar), false);
  adw_header_bar_set_show_back_button (ADW_HEADER_BAR (sidebar_header_bar), false);
  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (sidebar), sidebar_layout_slot);
  adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (sidebar), sidebar_header_bar);
  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (sidebar), stack_sidebar);
  return sidebar;
}

int
main (int argc, char **argv)
{
  adw_init ();

  GtkWidget *window = adw_window_new ();
  gtk_window_set_title (GTK_WINDOW (window), "GtkDiscus");
  gtk_window_set_default_size (GTK_WINDOW (window), 800, 600);

  view = adw_overlay_split_view_new ();
  

  stack = gtk_stack_new ();
  g_signal_connect (stack, "notify::visible-child", G_CALLBACK(on_stack_visible_child_changed), stack);

  gtk_stack_add_titled(GTK_STACK(stack), gtk_label_new("1"),"1","1");

  GtkWidget *sidebar = sidebar_new();
  adw_overlay_split_view_set_sidebar (ADW_OVERLAY_SPLIT_VIEW (view), sidebar);
  

  adw_window_set_content (ADW_WINDOW (window), view);
  gtk_window_present (GTK_WINDOW (window));

  while (g_list_model_get_n_items (gtk_window_get_toplevels ()) > 0)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}

