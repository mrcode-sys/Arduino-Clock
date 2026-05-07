#include <TimeLib.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <NTPClient.h>

#include <Preferences.h>

Preferences preferences;

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h> 
// Configuração do Display OLED
#define SCREEN_WIDTH 128 // OLED display width, in pixels
#define SCREEN_HEIGHT 64 // OLED display height, in pixels

// Declaration for an SSD1306 display connected to I2C (SDA, SCL pins)
// The pins for I2C are defined by the Wire-library. 
// On an arduino UNO:       A4(SDA), A5(SCL)
// On an arduino MEGA 2560: 20(SDA), 21(SCL)
// On an arduino LEONARDO:   2(SDA),  3(SCL), ...
#define OLED_RESET     -1 // Reset pin # (or -1 if sharing Arduino reset pin)
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);



const char* servidorNTP = "a.st1.ntp.br"; // Servidor NTP para pesquisar a hora

WiFiUDP ntpUDP; // Declaração do Protocolo UDP
const int fusoHorario = -14400; // Fuso horário em segundos (-04h = -14400 seg)

NTPClient timeClient(ntpUDP, servidorNTP, fusoHorario, 60000);

bool wifi_connected;
bool is_24_format = true;

char ssidE[64] = "";
char passwordE[64] = "";
// CORRIGIR SALVAMENTO NA MEMORIA
void display_text_center(char text[], int size, int x, int y){
  display.setTextSize(size);
  display.setTextColor(WHITE);
  display.setCursor(x,y);
  display.print(text);
}

bool wifi_connect(char* ssid,char* password) {
  int retries = 0;

  Serial.println(ssid);
  Serial.println(password);

    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
      retries ++;
      if (retries > 40) {
        Serial.println("Erro ao conectar ao WiFi");

        display.clearDisplay();
        display_text_center("WiFi Error", 1, 1, 64);
        display.display();
        delay(1000);

        return false;
      }

      display.clearDisplay();
      display_text_center("...", 1, 20, 64);
      display.display();


      Serial.print(".");

      delay(500);
    }
  
  if (strlen(ssidE) == 0 || strcmp(ssidE, ssid) != 0) {
    preferences.putString("ssid", ssid);
    Serial.println("Credenciais salvas!");
  }
  if (strlen(passwordE) == 0 || strcmp(passwordE, password) != 0) {
    preferences.putString("password", password);
    Serial.println("Credenciais salvas!");
  }

  Serial.print("WiFi conectado. Endereço IP: ");  
  Serial.println(WiFi.localIP());

  display.clearDisplay();
  display_text_center("WiFi Ok", 1, 16, 64);
  display.display();
  delay(1000);


  return true;
}

int set_date_time(int datetime[6]){

  if (!datetime && WL_CONNECTED){
    Serial.println("Atualizando data e hora via NTP");
      
    display.clearDisplay();
    display_text_center("WiFi DateTime Update", 1, 1, 64);
    display.display();
    delay(1000);

    timeClient.begin();
    
    timeClient.update();
    Serial.println(timeClient.getDay());

    unsigned long NTP_time = timeClient.getEpochTime();

    setTime(NTP_time);
    Serial.println("Atualizado");

    display.clearDisplay();
    display_text_center("Success", 1, 10, 64);
    display.display();
    delay(1000);

    return true;
  } else if (datetime){
    Serial.println("Atualizando data e hora Manualmente");

    display.clearDisplay();
    display_text_center("Manually DateTime Update", 1, 1, 64);
    display.display();
    delay(1000);

    int H = datetime[0];
    int M = datetime[1];
    int S = datetime[2];
    int D = datetime[3];
    int m = datetime[4];
    int Y = datetime[5];

    Serial.print("H: ");
    Serial.print(H);
    Serial.print("M: ");
    Serial.print(M);
    Serial.print("S: ");
    Serial.println(S);


    setTime(H, M, S, D, m, Y);

    display.clearDisplay();
    display_text_center("Success", 1, 10, 64);
    display.display();
    delay(1000);

  }
  return false;
}

char** search_args(const char *input){

  static char msg[64]; 
  strncpy(msg, input, sizeof(msg) - 1);
  msg[sizeof(msg) - 1] = '\0';

  static char *args[6]; 


  char *arg = strtok(msg, " ");

  int count = 0;
  while (arg!=NULL && count < 6) {
    args[count] = arg;
    count ++;
    arg = strtok(NULL, " ");
  }

  return args;
}

int functions_selector(){
  if (Serial.available() > 0 ) {
    String input = Serial.readString();
    input.trim();
    char** args = search_args(input.c_str());

    if (strcmp(args[0], "wifi_connect") == 0) {
      wifi_connected = wifi_connect(args[1], args[2]);
    }
    else if (strcmp(args[0], "datetime_update") == 0) {
      if (wifi_connected == true) {
        bool NTP_datetime = set_date_time(NULL);
      }
      if ((strcmp(args[1], "manually") == 0)) {
        int datetime[6];

        int count = 0;
        while (count < 6) {
          char *svalue = args[count + 2];
          
          // Adicione [0] para pegar o caractere, não o ponteiro
          int value = atoi(svalue); 
          
          datetime[count] = value;
          count++;
        }

        bool NTP_datetime = set_date_time(datetime);
      }
    } else if (strcmp(args[0], "format12")){
      is_24_format = true;
    } else if (strcmp(args[0], "format24")) {
      is_24_format = false;
    }
  }
  return 0;
}


void display_weekday(int d) {
  const char *weekdays[7] = {"SU", "MO", "TU", "WE", "TH", "FR", "SA"};

  int spacing = 18; // Distância horizontal entre os centros dos quadrados
  int size = 15;    // Tamanho do quadrado
  int radius = 5;   // Arredondamento

  for (int i = 0; i < 7; i++) {
    int yPos = 1 + (i * spacing);
    
    // Desenha o contorno para todos os dias
    display.drawRoundRect(1, yPos, size, size, radius, WHITE);

    display.setTextSize(1);
    display.setTextColor(WHITE);
    display.setCursor(3,yPos + (size / 2) - 3);
    display.print(weekdays[i]);

    // Se for o dia atual (ajustado para d começar em 1), preenche o quadrado
    if (d == (i + 1)) {
      display.fillRoundRect(1, yPos, size, size, radius, WHITE);
      display.setTextSize(1);
      display.setTextColor(BLACK);
      display.setCursor(3,yPos + (size / 2) - 3);
      display.print(weekdays[i]);
    }
  }
}

void setup() {

  Serial.begin(9600);
  delay(2000); 
  
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("Falha no OLED"));
    for (;;); // Para o programa aqui se falhar
  }
  preferences.begin("config", false); // "false" permite editar
  display.setRotation(1);
  display.clearDisplay();
  display.display();

  delay(1000);

  preferences.getString("ssid", ssidE, sizeof(ssidE));
  preferences.getString("password", passwordE, sizeof(passwordE));

  if (ssidE[0] != '\0' && passwordE[0] != '\0') {
    bool wifi_connected = wifi_connect(ssidE, passwordE);
    if (wifi_connected) {
      bool NTP_datetime = set_date_time(NULL);
    }
  }

}

void loop() {
  int function = functions_selector();

  Serial.print(hour());
  Serial.print(":");
  Serial.print(minute());
  Serial.print(":");
  Serial.println(second());

  char hour_str[3];
  char min_str[3];
  char sec_str[3];
  char date[20];

  Serial.println(is_24_format);

  if (is_24_format) {
    sprintf(hour_str, "%02d", hour());  // Formato 24h usa hour()
  } else {
    sprintf(hour_str, "%02d", hourFormat12());  // Formato 12h usa hourFormat12()
  }

  sprintf(date, "%02d/%02d/%02d", day(), month(), year() % 100);
  sprintf(min_str, "%02d", minute());
  sprintf(sec_str, "%02d", second());

  display.clearDisplay();
  display_text_center(date, 1, 16, 1);
  display_text_center(hour_str, 4, 16, 32);
  display_text_center(min_str, 4, 16, 64);
  display_text_center(sec_str, 2, 37, 96);

  if (!is_24_format) {  // Só mostra AM/PM no formato 12h
    if (isAM()) {
      display_text_center("AM", 2, 37, 15);
    } else {
      display_text_center("PM", 2, 37, 15);
    }
  }
  display_weekday(weekday());
  
  display.display();

}