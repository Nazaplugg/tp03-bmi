//https://github.com/Nazaplugg/tp3/tree/tpIntegrador
//https://web.telegram.org/a/#9291341117

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <curl/curl.h>
#include <time.h>
#define TAM_URL 512
int offset = 0;

struct memory {
  char *response;
  size_t size;
};

static size_t cb(char *data, size_t size, size_t nmemb, void *clientp)
{
  size_t realsize = size * nmemb;
  struct memory *mem = clientp;

  char *ptr = realloc(mem->response, mem->size + realsize + 1);
  if(!ptr)
    return 0;  /* out of memory */

  mem->response = ptr;
  memcpy(&(mem->response[mem->size]), data, realsize);
  mem->size += realsize;
  mem->response[mem->size] = '\0';

  return realsize;
}

void registro_mensajes(time_t t, const char *nombre, const char *texto) {
  char hora[32];
  struct tm *tm_info = localtime(&t);
  if (tm_info == NULL)
    return;
  strftime(hora, sizeof(hora), "%H:%M:%S", tm_info);

  FILE *log = fopen("mensajes.log", "a");
  if (log == NULL) {
    printf("No se pudo abrir el archivo de registro.\n");
    return;
  }
  fprintf(log, "%s | %s | %s\n", hora, nombre, texto);
  fclose(log);
}

long extraer_fecha(struct memory chunk) {
  char *p = strstr(chunk.response, "\"date\":");
  if (p == NULL)
    return -1;

  return atol(p + strlen("\"date\":"));
}

int sendMessage(CURL *curl, CURLcode res, char *token, long chat_id, char *nombre, char *mensaje_chat){
  char mensaje [256];
  char api_url[TAM_URL];
  if(mensaje_chat == NULL) {
    return -1;
  }

  if(strcasestr(mensaje_chat, "hola") != NULL) {

    snprintf(mensaje, 256, "Hola, %s", nombre);

    char *escaped_mensaje = curl_easy_escape(curl, mensaje, 0);

    if(escaped_mensaje == NULL) {
      printf("Error al escapar el mensaje.\n");
      return -1;
    }

    snprintf(api_url, TAM_URL, "https://api.telegram.org/bot%s/sendMessage?chat_id=%ld&text=%s", token, chat_id, escaped_mensaje);
    curl_easy_setopt(curl, CURLOPT_URL, api_url);
    res = curl_easy_perform(curl);
    curl_free(escaped_mensaje);

    if (res != 0) {
      printf("Error Código: %d\n", res);
      return -1;
    }
    registro_mensajes(time(NULL), "Bot", mensaje);
  }
  else if(strcasestr(mensaje_chat, "chau") != NULL) {
    snprintf(mensaje, 256, "Chau, %s", nombre);
    char *escaped_mensaje = curl_easy_escape(curl, mensaje, 0);

    if(escaped_mensaje == NULL) {
      printf("Error al escapar el mensaje.\n");
      return -1;
    }

    snprintf(api_url, TAM_URL, "https://api.telegram.org/bot%s/sendMessage?chat_id=%ld&text=%s", token, chat_id, escaped_mensaje);
    curl_easy_setopt(curl, CURLOPT_URL, api_url);
    res = curl_easy_perform(curl);
    curl_free(escaped_mensaje);

    if (res != 0) {
      printf("Error Código: %d\n", res);
      return -1;
    }
    registro_mensajes(time(NULL), "Bot", mensaje);
  }
return 0;
}

void limpiar_memoria(struct memory *chunk) {
    if (chunk->response != NULL) {
        free(chunk->response);
        chunk->response = NULL;
        chunk->size = 0;
    }
}

void limpiar_parametros(char *token, char *api_url) {
    if (token != NULL) {
        free(token);
        token = NULL;
    }
    if (api_url != NULL) {
        free(api_url);
        api_url = NULL;
    }
}

long extraer_update_id(struct memory chunk){
  char *p = strstr(chunk.response, "\"update_id\":");
  if (p == NULL)
    return -1;
  p = p + strlen("\"update_id\":");
  long update_id = atol(p);
  printf("Update ID: %ld\n", update_id);
  return update_id;
}

long extraer_chat_id(struct memory chunk){
  char *chat = strstr(chunk.response, "\"chat\":");
  if (chat == NULL) {
    return -1;
  }
  char *q = strstr(chat, "\"id\":");
  if (q == NULL) {
    return -1;
  }
  q = q + strlen("\"id\":");
  long chat_id = atol(q);
  printf("Chat ID: %ld\n", chat_id);
  return chat_id;
}

char *extraer_nombre_chat(struct memory chunk){
  char *chat = strstr(chunk.response, "\"chat\":");
  if (chat == NULL) {
    return NULL;
}
char *name = strstr(chat, "\"first_name\":");
if (name == NULL) {
    return NULL;
}
  name = name + strlen("\"first_name\":") + 1;  // +1 para omitir la comilla inicial
  char *end_name = strchr(name, '"');
  if (end_name == NULL) {
    return NULL;
  }
  size_t tam_name = end_name - name;
  char *nombre = malloc(tam_name + 1);
  if (nombre == NULL) {
    printf("Error al reservar memoria para el nombre.\n");
    return NULL;
  }
  strncpy(nombre, name, tam_name);
  nombre[tam_name] = '\0';
  printf("El nombre es: %s\n", nombre);
  return nombre;
}

char *extraer_mensaje_chat(struct memory chunk){

  char *chat = strstr(chunk.response, "\"chat\":");
  if (chat == NULL) {
    return NULL;
  }
  char *texto = strstr(chat, "\"text\":");
if (texto == NULL) {
    return NULL;
}
  texto = texto + strlen("\"text\":") + 1;
  char *end_text = strchr(texto, '"');
  if (end_text == NULL) {
    return NULL;
  }
  size_t tam_text = end_text - texto;
  char *mensaje = malloc(tam_text + 1);
  if (mensaje == NULL) {
    printf("Error al reservar memoria para el texto.\n");
    return NULL;
  }
  strncpy(mensaje, texto, tam_text);
  mensaje[tam_text] = '\0';
  printf("El mensaje es: %s\n", mensaje);
  return mensaje;
}

int main(int argc, char *argv[]){

  if(argc < 2){
    printf("No se proporcionó el archivo con el token.\n");
    return 1;
  }
  printf("Archivo proporcionado: %s\n", argv[1]);

  FILE *archivo = fopen(argv[1], "r");
  if (archivo == NULL) {
    printf("Error al abrir el archivo.\n");
    return 1;
  }

  char *token = malloc(256 * sizeof(char));
  if (token == NULL) {
    printf("Error al reservar memoria para el token.\n");
    fclose(archivo);
    return 1;
  }

  if (fgets(token, 256, archivo) == NULL) {
    printf("Error en la lectura del archivo.\n");
    free(token);
    fclose(archivo);
    return 1;
  }
  fclose(archivo);

  char *api_url = malloc(TAM_URL * sizeof(char));
  if (api_url == NULL) {
    printf("Error al reservar memoria para la URL.\n");
    free(token);
    return 1;
  }
    
  snprintf(api_url, TAM_URL, "https://api.telegram.org/bot%s/getUpdates", token);

  CURLcode res;
  CURL *curl = curl_easy_init();
  struct memory chunk = {0};

  do{

    limpiar_memoria(&chunk);
    sleep(2);

  if(curl) {
    curl_easy_setopt(curl, CURLOPT_URL, api_url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&chunk);

    res = curl_easy_perform(curl);
    if (res != 0) {
      printf("Error Código: %d\n", res);
      continue;
    }
    
  offset = 1 + extraer_update_id(chunk);
  if(offset == 0){
    continue;
  }
  snprintf(api_url, TAM_URL, "https://api.telegram.org/bot%s/getUpdates?offset=%d", token, offset);

long chat_id = extraer_chat_id(chunk);
  if(chat_id == -1){
    printf("No se pudo extraer el chat_id.\n");
    continue;
  }

char *nombre_chat = extraer_nombre_chat(chunk);
  if(nombre_chat == NULL){
    printf("No se pudo extraer el nombre del chat.\n");
    continue;
  }

char *mensaje_chat = extraer_mensaje_chat(chunk);
  if(mensaje_chat == NULL){
    printf("No se pudo extraer el mensaje del chat.\n");
    free(nombre_chat);
    continue;
  }

  registro_mensajes((time_t)extraer_fecha(chunk), nombre_chat, mensaje_chat);
  sendMessage(curl, res, token, chat_id, nombre_chat, mensaje_chat);
  free(nombre_chat);
  free(mensaje_chat);
  }

}while(1);
  limpiar_parametros(token, api_url);
  curl_easy_cleanup(curl);
  }