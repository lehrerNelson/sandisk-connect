# sandisk-connect

Conecta o SanDisk Connect Wireless Stick (SDWS4) a uma rede
Wi-Fi cuja senha voce conhece, sem o aplicativo descontinuado.

1. Ligue o pendrive e conecte o Mac no Wi-Fi dele.
2. Compile: clang -O2 -o sandisk main.c
3. Rode: ./sandisk
4. Informe o nome e a senha da rede de destino.
5. Desligue e ligue o pendrive perto da rede.
   LED piscando duas vezes = conectado.

Rede de destino precisa ser WPA2 (ou WPA2/WPA3).
WPA3 puro nao funciona neste pendrive antigo.
