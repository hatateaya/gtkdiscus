#include <libsoup/soup.h>

GVariantDict *uid_to_user_index;
GVariantDict *cid_to_channel_index;
GVariantDict *origin_to_uid;

struct Channel
{
  char *cid;
  char *uids[1000];
  int uids_count;
} channels[1000];

int channel_count = 0;

struct User
{
  char *uid;
  char *cids[1000];
  int cids_count;
  SoupWebsocketConnection *conn;
} users[1000];
int user_count = 0;

void
dict_init ()
{
  g_message ("%s", __func__);
  uid_to_user_index = g_variant_dict_new (NULL);
  cid_to_channel_index = g_variant_dict_new (NULL);
  origin_to_uid = g_variant_dict_new (NULL);
}

void
user_join_channel (char *uid, char *cid)
{
  g_message ("%s %s %s", __func__, uid, cid);
  int user_index = 0;
  g_variant_dict_lookup (uid_to_user_index, uid, "u", &user_index);
  users[user_index].cids[users[user_index].cids_count] = cid;
  users[user_index].cids_count++;

  int channel_index = 0;
  if (!g_variant_dict_contains (cid_to_channel_index, cid))
    {
      channels[channel_count].cid = cid;
      g_variant_dict_insert (cid_to_channel_index, cid, "u", channel_count);
      channel_index = channel_count;
      channel_count++;
    }
  else
    {
      g_variant_dict_lookup (cid_to_channel_index, cid, "u", &channel_index);
    }
  channels[channel_index].uids[channels[channel_index].uids_count] = uid;
  channels[channel_index].uids_count++;
}

void
user_exit_channel (char *uid, char *cid)
{
  g_message ("%s %s %s", __func__, uid, cid);
  int channel_index = 0;
  g_variant_dict_lookup (cid_to_channel_index, cid, "u", &channel_index);
  for (int i = 0; i < channels[channel_index].uids_count; i++)
    {
      if (g_str_equal (channels[channel_index].uids[i], uid))
        {
          channels[channel_index].uids[i] = NULL;
          break;
        }
    }
}

void
user_online (char *uid,
             SoupWebsocketConnection *conn)
{
  g_message ("%s %s", __func__, uid);
  users[user_count].uid = uid;
  users[user_count].conn = conn;
  g_variant_dict_insert (uid_to_user_index, uid, "u", user_count);
  user_count++;
}

void
user_offline (char *uid)
{
  g_message ("%s %s", __func__, uid);
  int user_index = 0;
  g_variant_dict_lookup (uid_to_user_index, uid, "u", &user_index);
  for (int i = 0; i < users[user_index].cids_count; i++)
    {
      user_exit_channel (uid, users[user_index].cids[i]);
    }
}

void
send_message (char *uid, char *cid, char *msg)
{
  g_message ("%s %s %s %s", __func__, uid, cid, msg);
  int user_index = 0;
  g_variant_dict_lookup (uid_to_user_index, uid, "u", &user_index);
  char *text;
  text = g_strconcat ("hear ", cid, " ", msg, NULL);
  soup_websocket_connection_send_text (users[user_index].conn, text);
}

void
boardcast_message (char *cid, char *uid, char *msg)
{
  g_message ("%s %s %s %s", __func__, cid, uid, msg);
  int channel_index = 0;
  g_variant_dict_lookup (cid_to_channel_index, cid, "u", &channel_index);
  for (int i = 0; i < channels[channel_index].uids_count; i++)
    {
      if (channels[channel_index].uids[i] != NULL)
        {
          send_message (channels[channel_index].uids[i], cid,
                        g_strconcat (uid, ":&sp", msg, NULL));
        }
    }
}

static void
on_message (SoupWebsocketConnection *ws,
            SoupWebsocketDataType type,
            GBytes *message,
            gpointer user_data)
{
  g_message ("%s", __func__);
  g_message ("conn: %ld", (long) ws);
  char *text = (char *) g_bytes_get_data (message, NULL);
  g_message ("text: %s", text);
  char **splited = g_strsplit (text, " ", 1000);
  if (splited[0] != NULL)
    {
      if (g_str_equal (splited[0], "online") && splited[1] != NULL)
        {
          g_variant_dict_insert (origin_to_uid,
                                 g_strdup_printf ("%ld", (long) ws),
                                 "s", splited[1]);
          user_online (splited[1], ws);
        }
      else if (g_str_equal (splited[0], "listen") && splited[1] != NULL)
        {
          char *uid;
          g_variant_dict_lookup (origin_to_uid,
                                 g_strdup_printf ("%ld", (long) ws),
                                 "s", &uid);
          user_join_channel (uid, splited[1]);
        }
      else if (g_str_equal (splited[0], "send") &&
               splited[1] != NULL &&
               splited[2] != NULL)
        {
          char *uid;
          g_variant_dict_lookup (origin_to_uid,
                                 g_strdup_printf ("%ld", (long) ws),
                                 "s", &uid);
          boardcast_message (splited[1], uid, splited[2]);
        }
    }
}

static void
on_closed (SoupWebsocketConnection *ws,
           gpointer user_data)
{
  g_message ("%s", __func__);
  g_message ("conn: %ld", (long) ws);
  char *uid;
  g_variant_dict_lookup (origin_to_uid,
                         g_strdup_printf ("%ld", (long) ws),
                         "s", &uid);
  g_object_unref (ws);
  if (!g_str_equal (uid, ""))
    {
      user_offline (uid);
    }
}

static void
callback (SoupServer *server,
          SoupServerMessage *msg,
          const char *path,
          SoupWebsocketConnection *connection,
          gpointer user_data)
{
  g_message ("%s", __func__);
  g_object_ref (connection);
  g_message ("conn: %ld", (long) connection);
  g_variant_dict_insert (origin_to_uid,
                         g_strdup_printf ("%ld", (long) connection),
                         "s", "");
  g_signal_connect (connection, "message", G_CALLBACK (on_message), NULL);
  g_signal_connect (connection, "closed", G_CALLBACK (on_closed), NULL);
}

int
main (int argc,
      char **argv)
{
  dict_init ();
  SoupServer *server = soup_server_new ("server-header", "gtkdiscus_server",
                                        NULL);
  soup_server_add_websocket_handler (server, NULL, NULL, NULL,
                                     callback, NULL, NULL);
  soup_server_listen_all (server, 3721, 0, NULL);
  g_main_loop_run (g_main_loop_new (NULL, FALSE));
}

