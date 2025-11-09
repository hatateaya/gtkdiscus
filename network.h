#ifndef INCLUDES
#define INCLUDES
#include <adwaita.h>
#include <gtk/gtk.h>
#include <libsoup/soup.h>
#endif

void network_send (char *message);

void network_send_message (char *channel_id, char *message);

void network_on_message (SoupWebsocketConnection *ws,
                         SoupWebsocketDataType type,
                         GBytes *message,
                         gpointer user_data);
void network_connect_callback (GObject *source_object,
                               GAsyncResult *res,
                               gpointer data);
void network_init ();

extern SoupSession *session;
extern SoupWebsocketConnection *connection;

