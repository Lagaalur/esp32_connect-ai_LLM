#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>

// ================= KONFIGURASI =================
const char* ssid = " ";//nama wifi anda
const char* password = " ";//pasword wifi anda

// API Key anda isi disini)
const char* openRouterKey = " "; 
//NOTE
// karena api key memiliki akses ke saldo pribadi , anda harus mendapatkan dan menggunakan api key anda sendiri di layanan llm ai seperti open router , open ai , ollama atau yang lain


//GANTI DENGAN MODEL AI YANG ANDA GUNAKAN  CONTOH: GEMINI , GPT , ARCEE ATAU LAINNNYA
const char* modelName = "arcee-ai/trinity-large-preview:free";

// ================= VARIABEL =================
String inputLine = "";
bool waitingResponse = false;

// ================= FUNGSI BUILD JSON =================
String buildJSON(const char* prompt) {
  DynamicJsonDocument payload(4096);
  payload["model"] = modelName;
  
  JsonArray msgs = payload.createNestedArray("messages");
  
  JsonObject sys = msgs.createNestedObject();
  sys["role"] = "system";
  sys["content"] = "anda beperan sebagai robot kucing galak yang terintegrasi dengan arduino  , Jawab dengan singkat , logis , humoris tapi galak , maksimal 3 kalimat .";
  
  JsonObject user = msgs.createNestedObject();
  user["role"] = "user";
  user["content"] = prompt;
  
  payload["max_tokens"] = 250;
  payload["temperature"] = 0.8;
  payload["stream"] = true;
  
  String jsonString;
  serializeJson(payload, jsonString);
  return jsonString;
}

// ================= FUNGSI ASK OPENROUTER =================


String askOpenRouterStream(const char* prompt) {
  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  http.setTimeout(10000);

  String url = "https://openrouter.ai/api/v1/chat/completions";

  if (http.begin(client, url)) {
    http.addHeader("Content-Type", "application/json");
    http.addHeader("Authorization", "Bearer " + String(openRouterKey));
    http.addHeader("HTTP-Referer", "http://esp32.local");

    String jsonString = buildJSON(prompt);
    // Paksa stream = true
    jsonString.replace("\"stream\":false", "\"stream\":true");

    int httpResponseCode = http.POST(jsonString);

    if (httpResponseCode > 0) {
      // Ambil client langsung untuk baca chunk SSE
      WiFiClient *stream = http.getStreamPtr();
      String fullReply = "";

      while (stream->connected()) {
        String line = stream->readStringUntil('\n');
        line.trim();
        if (line.length() == 0) continue;

        if (line.startsWith("data: ")) {
          String jsonPart = line.substring(6);
          if (jsonPart == "[DONE]") break;

          DynamicJsonDocument chunk(1024);
          DeserializationError err = deserializeJson(chunk, jsonPart);
          if (!err) {
            // Delta content bisa kosong atau ada
            if (chunk["choices"][0]["delta"].containsKey("content")) {
              String delta = chunk["choices"][0]["delta"]["content"].as<String>();
              Serial.print(delta);   // tampilkan langsung di Serial
              fullReply += delta;    // simpan untuk return
            }
          }
        }
      }

      http.end();
      return fullReply;
    } else {
      String err = "HTTP Error: " + String(httpResponseCode);
      http.end();
      return err;
    }
  } else {
    return "Gagal menyambung ke server";
  }
}

// ================= SETUP =================


void setup() {
  pinMode(2, OUTPUT);
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n=== ESP32 to OpenRouter (Cloud AI) ===");
  
  WiFi.begin(ssid, password);
  Serial.print("Menghubungkan ke WiFi");
  
  while (WiFi.status() != WL_CONNECTED) {
    digitalWrite(2, LOW);
    delay(500);
    Serial.print(".");
  }
  
  digitalWrite(2, HIGH);
  Serial.println("\nTerhubung!");
  Serial.println("IP ESP32: " + WiFi.localIP().toString());
  Serial.println("Ketik pesan di Serial Monitor lalu ENTER:");
  Serial.print("> ");
}

// ================= LOOP =================
void loop() {
  if (!waitingResponse && Serial.available()) {
    char c = Serial.read();
    if (c == '\r') return;
    if (c == '\n') {
      inputLine.trim();
      if (inputLine.length() == 0) {
        Serial.print("> ");
        return;
      }
      
      Serial.println("\nAlur: " + inputLine);
      Serial.println("Memproses via Cloud ...");
      
      waitingResponse = true;

       Serial.println("\nRobot kucing : ");
      //String reply = askOpenRouter(inputLine.c_str());
      String reply = askOpenRouterStream(inputLine.c_str());

      waitingResponse = false;
      
      //Serial.println("\nRobot kucing:");
      //Serial.println(reply);
      //Serial.println("\n> ");
      inputLine = "";
    } else {
      inputLine += c;
    }
  }
}
/*NOTE 
Setelah upload program pada board esp32 anda , Buka serial monitor untuk berinteraksi dengan LLM AI.
 SOURCE CODE ini memungkinkan hardware anda terhubung ke berbagai model ai llm  melalui cloud , dan berinteraksi pesan text melalui serial monitor , 
 anda bisa mengembangkan source code ini untuk berbagai kebutuhan teknis yang memerlukan ai llm