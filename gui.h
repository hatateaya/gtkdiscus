#ifndef INCLUDES
#define INCLUDES
#include <adwaita.h>
#include <gtk/gtk.h>
#include <libsoup/soup.h>
#endif

void critical_dialog_present (char *message);
void main_stack_add (char *channel_id);
void history_add (char *channel_id, char *message);
void refresh_main_text_buffer ();
extern void on_text_input_apply (GtkWidget *text_input, gpointer data);
extern void on_stack_visible_child_changed (GtkWidget *stack, gpointer data);
GtkWidget *main_content_new (char *channel_id);
GtkWidget *main_sidebar_new ();
void main_window_present ();
void main_stack_init ();
void join_dialog_present ();
void login_dialog_present ();
void gui_init();

extern GVariantDict *history_dict;
extern GtkWidget *main_view;
extern GtkWidget *main_window;
extern GtkWidget *main_stack;
extern GtkTextBuffer *main_text_buffer;
extern char *current_channel_id;

