#include "gui.h"
#include "main.h"
#include "network.h"

SoupSession *session;
SoupWebsocketConnection *connection;

void
network_send (char *text)
{
  soup_websocket_connection_send_text (connection, text);
}

void
network_send_message (char *channel_id, char *message)
{

  GString *str = g_string_new (message);
  g_string_replace (str, " ", "&sp", 0);
  network_send (g_strconcat ("send ", channel_id, " ", g_string_free (str, false), NULL));
}

void
network_on_message (SoupWebsocketConnection *ws,
                    SoupWebsocketDataType type,
                    GBytes *message,
                    gpointer user_data)
{
  g_message ("%s", __func__);
  char *text = (char *) g_bytes_get_data (message, NULL);
  g_message ("message: %s", text);
  char **splited = g_strsplit (text, " ", -1);
  if (splited[0] != NULL)
    {
      if (g_str_equal (splited[0], "hear") && splited[1] != NULL && splited[2] != NULL)
        {
          GString *str = g_string_new (splited[2]);
          g_string_replace (str, "&sp", " ", 0);
          history_add (splited[1], g_string_free (str, false));
          return;
        }
    }
}

void
network_connect_callback (GObject *source_object,
                          GAsyncResult *res,
                          gpointer data)
{
  g_message ("%s", __func__);
  connection = soup_session_websocket_connect_finish (session, res, NULL);
  if (connection != NULL)
    {
      g_signal_connect (connection, "message", G_CALLBACK (network_on_message), NULL);
      login_dialog_present ();
    }
  else
    {
      critical_dialog_present ("Connection Failed");
    }
}

void
network_init ()
{
  g_message ("%s", __func__);
  session = soup_session_new ();
  soup_session_websocket_connect_async (session,
                                        soup_message_new ("GET", "http://localhost:3721/"),
                                        NULL, NULL, 0, NULL, network_connect_callback, NULL);
}

