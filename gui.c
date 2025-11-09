#include "gui.h"
#include "main.h"
#include "network.h"

GtkWidget *main_view;
GtkWidget *main_window;
GtkWidget *main_stack;
GtkTextBuffer *main_text_buffer;
char *current_channel_id;
GVariantDict *history_dict;

void
critical_dialog_present (char *message)
{
  GtkWidget *dialog = adw_message_dialog_new (GTK_WINDOW (main_window),
                                              "Critical Error", NULL);
  adw_message_dialog_format_body (ADW_MESSAGE_DIALOG (dialog),
                                  "%s", message);
  adw_message_dialog_add_responses (ADW_MESSAGE_DIALOG (dialog),
                                    "ok", "Oh I know...", NULL);
  g_signal_connect (dialog, "response", G_CALLBACK (exit), NULL);
  gtk_window_present (GTK_WINDOW (dialog));
}

void
main_stack_add (char *channel_id)
{
  g_message ("%s %s", __func__, channel_id);
  g_variant_dict_insert (history_dict, channel_id, "s", "");
  gtk_stack_add_titled (GTK_STACK (main_stack), gtk_label_new (""), channel_id, channel_id);
}

void
history_add (char *channel_id, char *message)
{
  g_message ("%s %s %s", __func__, channel_id, message);
  char *history = "system: GET HISTORY FAILED!";
  g_variant_dict_lookup (history_dict, channel_id, "s", &history);
  g_variant_dict_insert (history_dict, channel_id, "s",
                         g_strconcat (history, "\n", message, NULL));
  if (g_str_equal (channel_id, current_channel_id))
    {
      refresh_main_text_buffer ();
    }
}

void
refresh_main_text_buffer ()
{
  g_message ("%s", __func__);
  char *history = "system: get history failed";
  g_variant_dict_lookup (history_dict, current_channel_id, "s", &history);
  gtk_text_buffer_set_text (main_text_buffer, history, -1);
}

void
on_stack_visible_child_changed (GtkWidget *stack, gpointer data)
{
  g_message ("%s", __func__);
  current_channel_id = (char *) gtk_stack_get_visible_child_name (GTK_STACK (stack));
  g_message ("%s", current_channel_id);
  adw_overlay_split_view_set_content (ADW_OVERLAY_SPLIT_VIEW (main_view), main_content_new (current_channel_id));
}

void
on_text_input_apply (GtkWidget *text_input, gpointer data)
{
  g_message ("%s", __func__);
  g_message ("current_channel_id: %s", current_channel_id);
  char *input = (char *) gtk_editable_get_text (GTK_EDITABLE (text_input));
  g_message ("input: %s", input);
  network_send_message (current_channel_id, input);
  gtk_editable_set_text (GTK_EDITABLE (text_input), "");
}

GtkWidget *
main_content_new (char *channel_id)
{
  g_message ("%s %s", __func__, channel_id);
  gtk_window_set_title (GTK_WINDOW (main_window), channel_id);

  GtkWidget *text_view = gtk_text_view_new ();
  gtk_text_view_set_editable (GTK_TEXT_VIEW (text_view), false);
  gtk_text_view_set_left_margin (GTK_TEXT_VIEW (text_view), 16);
  gtk_text_view_set_top_margin (GTK_TEXT_VIEW (text_view), 16);
  gtk_text_view_set_right_margin (GTK_TEXT_VIEW (text_view), 16);
  gtk_text_view_set_bottom_margin (GTK_TEXT_VIEW (text_view), 16);
  gtk_text_view_set_monospace (GTK_TEXT_VIEW (text_view), true);
  main_text_buffer = gtk_text_view_get_buffer (GTK_TEXT_VIEW (text_view));
  refresh_main_text_buffer ();

  GtkWidget *text_input = adw_entry_row_new ();
  adw_entry_row_set_show_apply_button (ADW_ENTRY_ROW (text_input), true);
  adw_preferences_row_set_title (ADW_PREFERENCES_ROW (text_input),
                                 "Type what you want to say....");
  g_signal_connect (text_input, "apply", G_CALLBACK (on_text_input_apply), text_input);

  GtkWidget *content = adw_toolbar_view_new ();
  GtkWidget *content_header_bar = adw_header_bar_new ();
  adw_header_bar_set_show_title (ADW_HEADER_BAR (content_header_bar), true);
  adw_header_bar_set_show_end_title_buttons (ADW_HEADER_BAR (content_header_bar), true);
  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (content), adw_layout_slot_new ("content"));
  adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (content), content_header_bar);
  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (content), text_view);
  adw_toolbar_view_add_bottom_bar (ADW_TOOLBAR_VIEW (content), text_input);
  return content;
}

GtkWidget *
main_sidebar_new ()
{
  g_message ("%s", __func__);
  GtkWidget *stack_sidebar = gtk_stack_sidebar_new ();
  gtk_stack_sidebar_set_stack (GTK_STACK_SIDEBAR (stack_sidebar), GTK_STACK (main_stack));
  GtkWidget *sidebar_header_bar = gtk_header_bar_new ();
  gtk_header_bar_set_title_widget (GTK_HEADER_BAR (sidebar_header_bar), gtk_label_new (""));
  gtk_header_bar_set_show_title_buttons (GTK_HEADER_BAR (sidebar_header_bar), false);
  GtkWidget *button_add_channel = gtk_button_new_from_icon_name ("list-add-symbolic");
  g_signal_connect (button_add_channel, "clicked", G_CALLBACK (join_dialog_present), NULL);
  gtk_header_bar_pack_start (GTK_HEADER_BAR (sidebar_header_bar), button_add_channel);
  GtkWidget *sidebar = adw_toolbar_view_new ();
  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (sidebar), adw_layout_slot_new ("sidebar"));
  adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (sidebar), sidebar_header_bar);
  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (sidebar), stack_sidebar);
  return sidebar;
}

void
main_stack_init ()
{
  g_message ("%s", __func__);
  main_stack = gtk_stack_new ();
  g_signal_connect (main_stack,
                    "notify::visible-child",
                    G_CALLBACK (on_stack_visible_child_changed),
                    main_stack);
}

void
main_window_present ()
{
  g_message ("%s", __func__);
  main_stack_init ();
  main_view = adw_overlay_split_view_new ();
  adw_overlay_split_view_set_sidebar (ADW_OVERLAY_SPLIT_VIEW (main_view), main_sidebar_new ());
  main_window = adw_window_new ();
  gtk_window_set_default_size (GTK_WINDOW (main_window), 800, 600);
  adw_window_set_content (ADW_WINDOW (main_window), main_view);
  gtk_window_present (GTK_WINDOW (main_window));
}

GtkWidget *join_entry_row;
GtkWidget *join_dialog;

void
on_join ()
{
  g_message ("%s", __func__);
  char *channel_id = (char *) gtk_editable_get_text (GTK_EDITABLE (join_entry_row));
  if (!g_str_equal (channel_id, ""))
    {
      channel_id = g_strconcat ("#", channel_id,NULL);
      g_message ("channel_id: %s", channel_id);
      network_send (g_strconcat ("listen ", channel_id, NULL));
      main_stack_add (channel_id);
    }
  gtk_window_destroy (GTK_WINDOW (join_dialog));
}

void
join_dialog_present ()
{
  g_message ("%s", __func__);
  join_dialog = gtk_dialog_new_with_buttons ("Join Channel...", GTK_WINDOW (main_window),
                                             GTK_DIALOG_DESTROY_WITH_PARENT |
                                                 GTK_DIALOG_MODAL |
                                                 GTK_DIALOG_USE_HEADER_BAR,
                                             "Join", GTK_RESPONSE_OK,
                                             NULL);
  gtk_dialog_set_default_response (GTK_DIALOG (join_dialog), GTK_RESPONSE_OK);
  GtkWidget *content_area = gtk_dialog_get_content_area (GTK_DIALOG (join_dialog));
  join_entry_row = adw_entry_row_new ();
  gtk_widget_set_margin_top (join_entry_row, 16);
  gtk_widget_set_margin_bottom (join_entry_row, 16);
  gtk_widget_set_margin_start (join_entry_row, 16);
  gtk_widget_set_margin_end (join_entry_row, 16);
  adw_preferences_row_set_title (ADW_PREFERENCES_ROW (join_entry_row),
                                 "Type the id of channel that you want to join...");
  g_signal_connect_swapped (join_dialog, "response", G_CALLBACK (on_join), NULL);
  gtk_box_append (GTK_BOX (content_area), join_entry_row);
  gtk_widget_show (join_dialog);
}

GtkWidget *login_entry_row;
GtkWidget *login_dialog;

void
on_login ()
{
  g_message ("%s", __func__);
  char *user_id = (char *) gtk_editable_get_text (GTK_EDITABLE (login_entry_row));
  g_message ("user_id: %s", user_id);
  network_send (g_strconcat ("online ", user_id, NULL));
  gtk_window_destroy (GTK_WINDOW (login_dialog));
  join_dialog_present ();
}

void
login_dialog_present ()
{
  g_message ("%s", __func__);
  login_dialog = gtk_dialog_new_with_buttons ("User Login...", GTK_WINDOW (main_window),
                                              GTK_DIALOG_DESTROY_WITH_PARENT |
                                                  GTK_DIALOG_MODAL |
                                                  GTK_DIALOG_USE_HEADER_BAR,
                                              "Login", GTK_RESPONSE_OK, NULL);
  gtk_dialog_set_default_response (GTK_DIALOG (login_dialog), GTK_RESPONSE_OK);
  GtkWidget *content_area = gtk_dialog_get_content_area (GTK_DIALOG (login_dialog));
  login_entry_row = adw_entry_row_new ();
  gtk_widget_set_margin_top (login_entry_row, 16);
  gtk_widget_set_margin_bottom (login_entry_row, 16);
  gtk_widget_set_margin_start (login_entry_row, 16);
  gtk_widget_set_margin_end (login_entry_row, 16);
  adw_preferences_row_set_title (ADW_PREFERENCES_ROW (login_entry_row),
                                 "Type your user id...");
  g_signal_connect_swapped (login_dialog, "response", G_CALLBACK (on_login), NULL);
  gtk_box_append (GTK_BOX (content_area), login_entry_row);
  gtk_widget_show (login_dialog);
}

void
gui_init ()
{
  g_message ("%s", __func__);
  history_dict = g_variant_dict_new (NULL);
  adw_init ();
  main_window_present ();
}

