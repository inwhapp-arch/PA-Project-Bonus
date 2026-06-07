#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <curl/curl.h>
#include "cJSON.h"

// Structura pentru portofoliu
typedef struct nod {
    double value;
    double returnn;
    struct nod *next;
} Node;

// Structura pentru memoria curl
struct MemoryStruct {
    char *memory;
    size_t size;
};

// Callback pentru curl
static size_t WriteMemoryCallback(void *contents, size_t size, size_t nmemb, void *userp) {
    size_t realsize = size * nmemb;
    struct MemoryStruct *mem = (struct MemoryStruct *)userp;
    char *ptr = realloc(mem->memory, mem->size + realsize + 1);
    if (!ptr) return 0;
    mem->memory = ptr;
    memcpy(&(mem->memory[mem->size]), contents, realsize);
    mem->size += realsize;
    mem->memory[mem->size] = 0;
    return realsize;
}

// Funcția pentru preluarea datelor din API
double* get_open_prices(const char* symbol, const char* interval, const char* range, int *count_out) {
    CURL *curl_handle;
    struct MemoryStruct chunk = {malloc(1), 0};
    char url[256];
    sprintf(url, "https://query1.finance.yahoo.com/v8/finance/chart/%s?interval=%s&range=%s", symbol, interval, range);
    
    curl_handle = curl_easy_init();
    curl_easy_setopt(curl_handle, CURLOPT_URL, url);
    curl_easy_setopt(curl_handle, CURLOPT_WRITEFUNCTION, WriteMemoryCallback);
    curl_easy_setopt(curl_handle, CURLOPT_WRITEDATA, (void *)&chunk);
    curl_easy_setopt(curl_handle, CURLOPT_USERAGENT, "libcurl-agent/1.0");
    
    double *prices = NULL;
    if (curl_easy_perform(curl_handle) == CURLE_OK) {
        cJSON *json = cJSON_Parse(chunk.memory);
        cJSON *result = cJSON_GetArrayItem(cJSON_GetObjectItem(cJSON_GetObjectItem(json, "chart"), "result"), 0);
        cJSON *quote = cJSON_GetArrayItem(cJSON_GetObjectItem(cJSON_GetObjectItem(result, "indicators"), "quote"), 0);
        cJSON *open_prices = cJSON_GetObjectItem(quote, "open");
        
        *count_out = cJSON_GetArraySize(open_prices);
        prices = malloc((*count_out) * sizeof(double));
        for (int i = 0; i < *count_out; i++) {
            cJSON *val = cJSON_GetArrayItem(open_prices, i);
            prices[i] = cJSON_IsNumber(val) ? val->valuedouble : -1.0;
        }
        cJSON_Delete(json);
    }
    curl_easy_cleanup(curl_handle);
    free(chunk.memory);
    return prices;
}

int main() {
    int N;
    // Preluăm datele automat pentru AAPL
    double *prices = get_open_prices("AAPL", "1d", "1mo", &N);
    
    if (prices == NULL) {
        printf("Eroare la preluarea datelor.\n");
        return 1;
    }

    // Creare listă înlănțuită
    Node *first = malloc(sizeof(Node));
    Node *temp = first;
    for (int i = 0; i < N; i++) {
        temp->value = prices[i];
        temp->returnn = 0;
        if (i < N - 1) {
            temp->next = malloc(sizeof(Node));
            temp = temp->next;
        } else {
            temp->next = NULL;
        }
    }
    free(prices); // Nu mai avem nevoie de vectorul brut

    // Calcul randamente
    temp = first;
    while (temp != NULL && temp->next != NULL) {
        temp->next->returnn = (temp->next->value - temp->value) / temp->value;
        temp = temp->next;
    }

    // Calcul avgret
    double sum = 0;
    temp = first->next;
    while (temp != NULL) {
        sum += temp->returnn;
        temp = temp->next;
    }
    double avgret = sum / (N - 1);

    // Calcul sigma
    temp = first->next;
    double sum2 = 0;
    while (temp != NULL) {
        sum2 += pow(temp->returnn - avgret, 2);
        temp = temp->next;
    }
    double sigma = sqrt(sum2 / (N - 1));

    // Afișare
    printf("The sharpe ratio is %lf\n", avgret / sigma);
    
    return 0;
}