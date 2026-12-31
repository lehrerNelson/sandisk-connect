#include <CommonCrypto/CommonKeyDerivation.h>
#include <arpa/inet.h>
#include <ctype.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <termios.h>
#include <unistd.h>

static void codifica(char *saida, const unsigned char *entrada, int tamanho) {
    static const char hex[] = "0123456789ABCDEF";
    int j = 0;
    for (int i = 0; i < tamanho; i++) {
        unsigned char c = entrada[i];
        if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            saida[j++] = c;
        } else {
            saida[j++] = '%';
            saida[j++] = hex[c >> 4];
            saida[j++] = hex[c & 15];
        }
    }
    saida[j] = '\0';
}

static void envia(const char *corpo) {
    int s = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in endereco = {0};
    char pedido[4096];
    char resposta[4096];
    int n;
    endereco.sin_family = AF_INET;
    endereco.sin_port = htons(80);
    inet_pton(AF_INET, "172.25.63.1", &endereco.sin_addr);
    if (connect(s, (struct sockaddr *)&endereco, sizeof(endereco)) < 0) {
        puts("Nao alcancou o pendrive. Conecta no Wi-Fi dele.");
        exit(1);
    }
    snprintf(pedido, sizeof(pedido),
             "POST /settings.xml HTTP/1.0\r\n"
             "Host: 172.25.63.1\r\n"
             "Content-Type: application/x-www-form-urlencoded\r\n"
             "Content-Length: %zu\r\n\r\n%s",
             strlen(corpo), corpo);
    send(s, pedido, strlen(pedido), 0);
    while ((n = recv(s, resposta, sizeof(resposta) - 1, 0)) > 0) {
        resposta[n] = '\0';
        char *corpo_resposta = strstr(resposta, "\r\n\r\n");
        fputs(corpo_resposta ? corpo_resposta + 4 : resposta, stdout);
    }
    puts("");
    close(s);
}

static int testa_ip(const char *ip) {
    int s = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in endereco = {0};
    struct timeval tempo = {0, 200000};
    endereco.sin_family = AF_INET;
    endereco.sin_port = htons(80);
    inet_pton(AF_INET, ip, &endereco.sin_addr);
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tempo, sizeof(tempo));
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tempo, sizeof(tempo));
    int achou = 0;
    if (connect(s, (struct sockaddr *)&endereco, sizeof(endereco)) == 0) {
        char pedido[256];
        char resposta[2048];
        snprintf(pedido, sizeof(pedido), "GET /settings.xml HTTP/1.0\r\nHost: %s\r\n\r\n", ip);
        send(s, pedido, strlen(pedido), 0);
        int n = recv(s, resposta, sizeof(resposta) - 1, 0);
        if (n > 0) {
            resposta[n] = '\0';
            achou = strstr(resposta, "sandisk") || strstr(resposta, "SanDisk") ||
                    strstr(resposta, "myconnect");
        }
    }
    close(s);
    return achou;
}

static void procura(void) {
    if (testa_ip("172.25.63.1")) {
        puts("Achei: http://172.25.63.1/myconnect/");
        return;
    }
    struct ifaddrs *interfaces;
    getifaddrs(&interfaces);
    for (struct ifaddrs *atual = interfaces; atual; atual = atual->ifa_next) {
        if (!atual->ifa_addr || atual->ifa_addr->sa_family != AF_INET) {
            continue;
        }
        struct sockaddr_in *endereco = (struct sockaddr_in *)atual->ifa_addr;
        unsigned char *bytes = (unsigned char *)&endereco->sin_addr.s_addr;
        if (bytes[0] == 127) {
            continue;
        }
        printf("Varrendo %d.%d.%d.x ...\n", bytes[0], bytes[1], bytes[2]);
        for (int i = 1; i < 255; i++) {
            char ip[32];
            snprintf(ip, sizeof(ip), "%d.%d.%d.%d", bytes[0], bytes[1], bytes[2], i);
            if (testa_ip(ip)) {
                printf("Achei: http://%s/myconnect/\n", ip);
                freeifaddrs(interfaces);
                return;
            }
        }
    }
    freeifaddrs(interfaces);
    puts("Nao achei nesta rede.");
}

static void manual(void) {
    puts("sandisk-connect - manual");
    puts("1. Ligue o pendrive e conecte o Mac no Wi-Fi dele.");
    puts("2. Rode: ./sandisk");
    puts("3. Informe nome e senha da rede de destino.");
    printf("\033[1;33mAVISO: a rede precisa ser WPA2 (ou WPA2/WPA3). "
           "WPA3 puro nao funciona.\033[0m\n");
    puts("4. Desligue e ligue o pendrive perto da rede.");
    puts("5. LED piscando duas vezes = conectado.");
    puts("Direto nele: http://172.25.63.1/myconnect/");
    puts("Na rede do Mac: faixa 192.168.2.x, tente http://192.168.2.2/myconnect/");
    puts("Na rede de casa: faixa do roteador, veja o IP dele na lista do roteador.");
}

int main(int argc, char **argv) {
    char rede[64];
    char senha[128];
    char rede_cod[256];
    char senha_cod[512];
    char corpo[1024];
    unsigned char chave[32];
    struct termios antigo;
    struct termios novo;
    if (argc > 1 && (strcmp(argv[1], "--manual") == 0 || strcmp(argv[1], "-m") == 0)) {
        manual();
        return 0;
    }
    if (argc > 1 && (strcmp(argv[1], "--procurar") == 0 || strcmp(argv[1], "-p") == 0)) {
        procura();
        return 0;
    }
    printf("\033[1;33mAVISO: a rede precisa ser WPA2 (ou WPA2/WPA3). "
           "WPA3 puro nao funciona.\033[0m\n");
    printf("Nome da rede: ");
    fgets(rede, sizeof(rede), stdin);
    rede[strcspn(rede, "\n")] = '\0';
    printf("Senha da rede: ");
    tcgetattr(STDIN_FILENO, &antigo);
    novo = antigo;
    novo.c_lflag &= ~ECHO;
    tcsetattr(STDIN_FILENO, TCSANOW, &novo);
    fgets(senha, sizeof(senha), stdin);
    tcsetattr(STDIN_FILENO, TCSANOW, &antigo);
    puts("");
    senha[strcspn(senha, "\n")] = '\0';
    CCKeyDerivationPBKDF(kCCPBKDF2, senha, strlen(senha), (unsigned char *)rede, strlen(rede),
                         kCCPRFHmacAlgSHA1, 4096, chave, sizeof(chave));
    memset(senha, 0, sizeof(senha));
    codifica(rede_cod, (unsigned char *)rede, strlen(rede));
    codifica(senha_cod, chave, sizeof(chave));
    snprintf(corpo, sizeof(corpo), "group=saved&action=save&ssid=%s&security=wpa&password=%s",
             rede_cod, senha_cod);
    envia(corpo);
    snprintf(corpo, sizeof(corpo), "group=saved&action=connect&ssid=%s", rede_cod);
    envia(corpo);
    puts("Pronto. Desliga e liga o pendrive perto da rede.");
    puts("Direto nele: http://172.25.63.1/myconnect/");
    puts("Na rede do Mac: faixa 192.168.2.x, tente http://192.168.2.2/myconnect/");
    return 0;
}
