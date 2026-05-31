#include <WiFi.h>
#include <LittleFS.h>
#include <AsyncTCP.h>
#include <DNSServer.h>
#include <ESPAsyncWebServer.h>

typedef std::vector<String> StringList;
AsyncWebServer server(80);
DNSServer dnsServer;

struct Session {
  String token;
  String account;
  IPAddress ip;
  uint32_t expire;
};

Session session[5];

struct OnlineUser {
  String name;
  IPAddress ip;
  uint32_t lastSeen;
  uint32_t lastTypingTime;
  bool isTyping;
};

OnlineUser onlineUsers[20];
int onlineUserCount = 0;

String thisModuleId = "";

String readFile(const String& path) {
  if (!LittleFS.exists(path)) return "";
  File file = LittleFS.open(path, "r");
  if (!file) return "";
  String content = "";
  while (file.available()) {
    content += (char)file.read();
  }
  content.trim();
  file.close();
  return content;
}

void writeFile(const String& path, const String& value) {
  File file = LittleFS.open(path, "w");
  if (file) {
    file.print(value);
    file.close();
  }
}

String generateToken() {
  const char chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
  String token = "";
  for (int i = 0; i < 12; i++) {
    token += chars[rand() % strlen(chars)];
  }
  return token;
}

void saveToken(const String& token, String account, AsyncWebServerRequest *request) {
  IPAddress clientIP = request->client()->remoteIP();
  uint32_t now = millis();
  for (int i = 0; i < 5; i++) {
    if (session[i].token == "" || session[i].expire < now) {
      session[i].token = token;
      session[i].account = account;
      session[i].ip = clientIP;
      session[i].expire = now + 3600000;
      return;
    }
  }
  for (int i = 0; i < 5; i++) {
    if (session[i].ip == clientIP) {
      session[i].token = token;
      session[i].account = account;
      session[i].ip = clientIP;
      session[i].expire = now + 3600000;
      return;
    }
  }
  session[0].token = token;
  session[0].account = account;
  session[0].ip = clientIP;
  session[0].expire = now + 3600000;
}

void clearAllTokens() {
  for (int i = 0; i < 5; i++) {
    session[i].token = "";
    session[i].account = "";
    session[i].ip = IPAddress(0, 0, 0, 0);
    session[i].expire = 0;
  }
}

String isTokenValid(const String& token, AsyncWebServerRequest *request) {
  IPAddress clientIP = request->client()->remoteIP();
  uint32_t now = millis();
  for (int i = 0; i < 5; i++) {
    if (session[i].token == token && session[i].ip == clientIP && session[i].expire > now) {
      return session[i].account;
    }
  }
  return "invalid";
}

void updateOnlineUser(String name, IPAddress ip) {
  uint32_t now = millis();
  for (int i = 0; i < onlineUserCount; i++) {
    if (onlineUsers[i].name == name) {
      onlineUsers[i].lastSeen = now;
      onlineUsers[i].ip = ip;
      return;
    }
  }
  if (onlineUserCount < 20) {
    onlineUsers[onlineUserCount].name = name;
    onlineUsers[onlineUserCount].ip = ip;
    onlineUsers[onlineUserCount].lastSeen = now;
    onlineUsers[onlineUserCount].lastTypingTime = 0;
    onlineUsers[onlineUserCount].isTyping = false;
    onlineUserCount++;
  }
}

void updateTypingStatus(String name, bool isTyping) {
  uint32_t now = millis();
  for (int i = 0; i < onlineUserCount; i++) {
    if (onlineUsers[i].name == name) {
      onlineUsers[i].isTyping = isTyping;
      onlineUsers[i].lastTypingTime = now; 
      break;
    }
  }
}

void cleanupOfflineUsers() {
  uint32_t now = millis();
  for (int i = 0; i < onlineUserCount; i++) {
    if (now - onlineUsers[i].lastSeen > 10000) {
      for (int j = i; j < onlineUserCount - 1; j++) {
        onlineUsers[j] = onlineUsers[j + 1];
      }
      onlineUserCount--;
      i--;
    }
  }
}

void cleanupTypingUsers() {
  uint32_t now = millis();
  for (int i = 0; i < onlineUserCount; i++) {
    if (onlineUsers[i].isTyping && (now - onlineUsers[i].lastTypingTime > 5000)) {
      onlineUsers[i].isTyping = false;
    }
  }
}

String getOnlineUsersList() {
  String list = "[";
  for (int i = 0; i < onlineUserCount; i++) {
    if (i > 0) list += ",";
    list += "{\"name\":\"" + onlineUsers[i].name + "\"}";
  }
  list += "]";
  return list;
}

String getTypingUsersList() {
  String list = "[";
  bool first = true;
  for (int i = 0; i < onlineUserCount; i++) {
    if (onlineUsers[i].isTyping) {
      if (!first) list += ",";
      first = false;
      list += "\"" + onlineUsers[i].name + "\"";
    }
  }
  list += "]";
  return list;
}

int getNextMessageId() {
  int maxId = 0;
  if (LittleFS.exists("/messages")) {
    File root = LittleFS.open("/messages", "r");
    if (root) {
      File file = root.openNextFile();
      while (file) {
        String filename = file.name();
        if (filename.endsWith(".txt")) {
          int id = filename.substring(0, filename.length() - 4).toInt();
          if (id > maxId) maxId = id;
        }
        file = root.openNextFile();
      }
      root.close();
    }
  }
  return maxId + 1;
}

void saveMessageToLocal(String sender, String message, String time) {
  if (!LittleFS.exists("/messages")) {
    LittleFS.mkdir("/messages");
  }

  int newId = getNextMessageId();
  String filePath = "/messages/" + String(newId) + ".txt";
  File msgFile = LittleFS.open(filePath, "w");
  if (msgFile) {
    msgFile.println(sender);
    msgFile.println(message);
    msgFile.println(time);
    msgFile.close();
  }
}

String getCurrentWiFiMode() {
  String mode = readFile("/configs/mode.txt");
  if (mode == "") mode = "dhcp";
  return mode;
}

String getCurrentSSID() {
  return readFile("/configs/ssid.txt");
}

String getCurrentPassword() {
  return readFile("/configs/key.txt");
}

IPAddress getCurrentIP() {
  String ipStr = readFile("/configs/ip.txt");
  if (ipStr == "") return IPAddress(0, 0, 0, 0);
  IPAddress ip;
  ip.fromString(ipStr);
  return ip;
}

IPAddress getCurrentGateway() {
  String gwStr = readFile("/configs/gateway.txt");
  if (gwStr == "") return IPAddress(0, 0, 0, 0);
  IPAddress gw;
  gw.fromString(gwStr);
  return gw;
}

IPAddress getCurrentSubnet() {
  String snStr = readFile("/configs/subnet.txt");
  if (snStr == "") return IPAddress(255, 255, 255, 0);
  IPAddress sn;
  sn.fromString(snStr);
  return sn;
}

IPAddress getCurrentDNS() {
  String dnsStr = readFile("/configs/dns.txt");
  if (dnsStr == "") return IPAddress(8, 8, 8, 8);
  IPAddress dns;
  dns.fromString(dnsStr);
  return dns;
}

void saveNetworkConfig(String ssid, String password, String mode, String ip, String gateway, String subnet, String dns) {
  if (ssid != "") writeFile("/configs/ssid.txt", ssid);
  if (password != "") writeFile("/configs/key.txt", password);
  if (mode != "") writeFile("/configs/mode.txt", mode);
  if (ip != "") writeFile("/configs/ip.txt", ip);
  if (gateway != "") writeFile("/configs/gateway.txt", gateway);
  if (subnet != "") writeFile("/configs/subnet.txt", subnet);
  if (dns != "") writeFile("/configs/dns.txt", dns);
}

void connectToWiFi() {
  String ssid = getCurrentSSID();
  if (ssid == "") return;
  
  String password = getCurrentPassword();
  String mode = getCurrentWiFiMode();
  
  if (mode == "static") {
    IPAddress ip = getCurrentIP();
    IPAddress gateway = getCurrentGateway();
    IPAddress subnet = getCurrentSubnet();
    IPAddress dns = getCurrentDNS();
    
    if (ip != IPAddress(0,0,0,0)) {
      WiFi.config(ip, gateway, subnet, dns);
    }
  }
  
  WiFi.begin(ssid.c_str(), password.c_str());
}

String getRoomPin() {
  return readFile("/configs/pin.txt");
}

bool hasRoomPin() {
  String pin = getRoomPin();
  return (pin != "" && pin.length() > 0);
}

void saveRoomPin(const String& pin) {
  if (pin == "") {
    if (LittleFS.exists("/configs/pin.txt")) {
      LittleFS.remove("/configs/pin.txt");
    }
  } else {
    writeFile("/configs/pin.txt", pin);
  }
}


void setup() {
  LittleFS.begin(true);

  clearAllTokens();

  String apName = readFile("/configs/ap.txt");
  if (apName == "") apName = "Chatfy-ESP";
  
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(apName.c_str(), "", 1, 0, 4);
  WiFi.hostname("Chatfy-ESP");
  
  connectToWiFi();

  thisModuleId = WiFi.softAPmacAddress();

  server.onNotFound([](AsyncWebServerRequest * request) {
    request->redirect("/");
  });

  server.on("/", HTTP_GET, [](AsyncWebServerRequest * request) {
    request->send(LittleFS, "/chat.htm", "text/html");
  });

  server.on("/getnetworkinfo/", HTTP_GET, [](AsyncWebServerRequest * request) {
    String ssid = getCurrentSSID();
    String mode = getCurrentWiFiMode();
    String password = getCurrentPassword();
    
    String ip = "";
    String gateway = "";
    String subnet = "";
    String dns = "";
    
    if (mode == "static") {
      ip = readFile("/configs/ip.txt");
      gateway = readFile("/configs/gateway.txt");
      subnet = readFile("/configs/subnet.txt");
      dns = readFile("/configs/dns.txt");
    } else {
      ip = WiFi.localIP().toString();
      gateway = WiFi.gatewayIP().toString();
      subnet = WiFi.subnetMask().toString();
      dns = WiFi.dnsIP().toString();
    }
    
    String response = "{\"status\":\"ok\",";
    response += "\"ssid\":\"" + ssid + "\",";
    response += "\"password\":\"" + password + "\",";
    response += "\"mode\":\"" + mode + "\",";
    response += "\"ip\":\"" + ip + "\",";
    response += "\"gateway\":\"" + gateway + "\",";
    response += "\"subnet\":\"" + subnet + "\",";
    response += "\"dns\":\"" + dns + "\"}";
    
    request->send(200, "application/json", response);
  });

  server.on("/setnetwork/", HTTP_POST, [](AsyncWebServerRequest * request) {}, NULL, [](AsyncWebServerRequest * request, uint8_t *data, size_t len, size_t index, size_t total) {
    String body = "";
    for (size_t i = 0; i < len; i++) {
      body += (char)data[i];
    }
    
    String token = "";
    int tokenPos = body.indexOf("\"token\":\"");
    if (tokenPos != -1) {
      tokenPos += 9;
      int tokenEnd = body.indexOf("\"", tokenPos);
      token = body.substring(tokenPos, tokenEnd);
    }
    
    String account = isTokenValid(token, request);
    if (account == "invalid") {
      request->send(401, "application/json", "{\"status\":\"error\",\"message\":\"Unauthorized\"}");
      return;
    }
    
    String ssid = "";
    String password = "";
    String mode = "dhcp";
    String ip = "";
    String gateway = "";
    String subnet = "";
    String dns = "";
    
    int ssidPos = body.indexOf("\"ssid\":\"");
    if (ssidPos != -1) {
      ssidPos += 8;
      int ssidEnd = body.indexOf("\"", ssidPos);
      ssid = body.substring(ssidPos, ssidEnd);
    }
    
    int passPos = body.indexOf("\"password\":\"");
    if (passPos != -1) {
      passPos += 12;
      int passEnd = body.indexOf("\"", passPos);
      password = body.substring(passPos, passEnd);
    }
    
    int modePos = body.indexOf("\"mode\":\"");
    if (modePos != -1) {
      modePos += 8;
      int modeEnd = body.indexOf("\"", modePos);
      mode = body.substring(modePos, modeEnd);
    }
    
    int ipPos = body.indexOf("\"ip\":\"");
    if (ipPos != -1) {
      ipPos += 6;
      int ipEnd = body.indexOf("\"", ipPos);
      ip = body.substring(ipPos, ipEnd);
    }
    
    int gwPos = body.indexOf("\"gateway\":\"");
    if (gwPos != -1) {
      gwPos += 11;
      int gwEnd = body.indexOf("\"", gwPos);
      gateway = body.substring(gwPos, gwEnd);
    }
    
    int snPos = body.indexOf("\"subnet\":\"");
    if (snPos != -1) {
      snPos += 10;
      int snEnd = body.indexOf("\"", snPos);
      subnet = body.substring(snPos, snEnd);
    }
    
    int dnsPos = body.indexOf("\"dns\":\"");
    if (dnsPos != -1) {
      dnsPos += 7;
      int dnsEnd = body.indexOf("\"", dnsPos);
      dns = body.substring(dnsPos, dnsEnd);
    }
    
    if (ssid == "") {
      request->send(400, "application/json", "{\"status\":\"error\",\"message\":\"SSID cannot be empty\"}");
      return;
    }
    
    saveNetworkConfig(ssid, password, mode, ip, gateway, subnet, dns);
    
    request->send(200, "application/json", "{\"status\":\"ok\",\"message\":\"Network config saved. Changes will apply after restart.\"}");
  });

  server.on("/api/", HTTP_POST, [](AsyncWebServerRequest * request) {}, NULL, [](AsyncWebServerRequest * request, uint8_t *data, size_t len, size_t index, size_t total) {
    String body = "";
    for (size_t i = 0; i < len; i++) {
      body += (char)data[i];
    }

    String action = "";
    int actionPos = body.indexOf("\"action\":\"");
    if (actionPos != -1) {
      actionPos += 10;
      int actionEnd = body.indexOf("\"", actionPos);
      action = body.substring(actionPos, actionEnd);
    }

    if (action == "get") {
      String roomName = readFile("/configs/name.txt");
      if (roomName == "") roomName = "Chat Room";

      String output = "{\"name\":\"" + roomName + "\",\"messages\":[";
      int count = 0;

      if (LittleFS.exists("/messages")) {
        File root = LittleFS.open("/messages", "r");
        if (root) {
          bool first = true;
          File file = root.openNextFile();
          while (file) {
            String filename = file.name();
            if (filename.endsWith(".txt")) {
              String filePath = "/messages/" + filename;
              File msgFile = LittleFS.open(filePath, "r");
              if (msgFile) {
                String sender = msgFile.readStringUntil('\n');
                sender.trim();
                String message = msgFile.readStringUntil('\n');
                message.trim();
                String time = msgFile.readString();
                time.trim();
                msgFile.close();

                if (!first) output += ",";
                first = false;
                count++;

                String idStr = filename;
                idStr.replace(".txt", "");
                
                sender.replace("\"", "\\\"");
                message.replace("\"", "\\\"");
                
                output += "{\"id\":\"" + idStr + "\",";
                output += "\"sender\":\"" + sender + "\",";
                output += "\"text\":\"" + message + "\",";
                output += "\"time\":\"" + time + "\"}";
              }
            }
            file = root.openNextFile();
          }
          root.close();
        }
      }

      cleanupOfflineUsers();
      cleanupTypingUsers();
      
      output += "],\"count\":" + String(count) + ",";
      output += "\"online\":" + String(onlineUserCount) + ",";
      output += "\"onlineUsers\":" + getOnlineUsersList() + ",";
      output += "\"typingUsers\":" + getTypingUsersList() + "}";
      
      request->send(200, "application/json", output);
    } 
    else if (action == "heartbeat") {
      String username = "";
      int userPos = body.indexOf("\"username\":\"");
      if (userPos != -1) {
        userPos += 12;
        int userEnd = body.indexOf("\"", userPos);
        username = body.substring(userPos, userEnd);
      }

      if (username != "") {
        IPAddress clientIP = request->client()->remoteIP();
        updateOnlineUser(username, clientIP);
        cleanupOfflineUsers();
        cleanupTypingUsers();

        String roomName = readFile("/configs/name.txt");
        if (roomName == "") roomName = "Chat Room";

        String response = "{\"name\":\"" + roomName + "\",";
        response += "\"status\":\"ok\",";
        response += "\"online\":" + String(onlineUserCount) + ",";
        response += "\"onlineUsers\":" + getOnlineUsersList() + ",";
        response += "\"typingUsers\":" + getTypingUsersList() + "}";
        
        request->send(200, "application/json", response);
      } else {
        request->send(400, "application/json", "{\"error\":\"No username\"}");
      }
    }
    else if (action == "typing") {
      String username = "";
      bool isTyping = false;
      
      int userPos = body.indexOf("\"username\":\"");
      if (userPos != -1) {
        userPos += 12;
        int userEnd = body.indexOf("\"", userPos);
        username = body.substring(userPos, userEnd);
      }
      
      int typingPos = body.indexOf("\"typing\":");
      if (typingPos != -1) {
        typingPos += 9;
        int typingEnd = body.indexOf(",", typingPos);
        if (typingEnd == -1) typingEnd = body.indexOf("}", typingPos);
        String typingStr = body.substring(typingPos, typingEnd);
        typingStr.trim();
        isTyping = (typingStr == "true");
      }
      
      if (username != "") {
        updateTypingStatus(username, isTyping);
        request->send(200, "application/json", "{\"status\":\"ok\"}");
      } else {
        request->send(400, "application/json", "{\"error\":\"No username\"}");
      }
    }
    else {
      request->send(400, "application/json", "{\"error\":\"Unknown action\"}");
    }
  });

  server.on("/send", HTTP_POST, [](AsyncWebServerRequest * request) {}, NULL, [](AsyncWebServerRequest * request, uint8_t *data, size_t len, size_t index, size_t total) {
    String body = "";
    for (size_t i = 0; i < len; i++) {
      body += (char)data[i];
    }

    String sender = "";
    String message = "";
    String time = "";

    int senderPos = body.indexOf("\"sender\":\"");
    if (senderPos != -1) {
      senderPos += 10;
      int senderEnd = body.indexOf("\"", senderPos);
      sender = body.substring(senderPos, senderEnd);
    }

    int msgPos = body.indexOf("\"message\":\"");
    if (msgPos != -1) {
      msgPos += 11;
      int msgEnd = body.indexOf("\"", msgPos);
      message = body.substring(msgPos, msgEnd);
    }

    int timePos = body.indexOf("\"time\":\"");
    if (timePos != -1) {
      timePos += 8;
      int timeEnd = body.indexOf("\"", timePos);
      time = body.substring(timePos, timeEnd);
    }

    if (sender != "" && message != "") {
      saveMessageToLocal(sender, message, time);
      request->send(200, "application/json", "{\"status\":\"ok\"}");
    } else {
      request->send(400, "application/json", "{\"error\":\"Invalid data\"}");
    }
  });

  server.on("/getroompin/", HTTP_GET, [](AsyncWebServerRequest * request) {
    bool hasPin = hasRoomPin();
    String response = "{\"hasPin\":" + String(hasPin ? "true" : "false") + "}";
    request->send(200, "application/json", response);
  });

  server.on("/verifyroompin/", HTTP_POST, [](AsyncWebServerRequest * request) {}, NULL, [](AsyncWebServerRequest * request, uint8_t *data, size_t len, size_t index, size_t total) {
    String body = "";
    for (size_t i = 0; i < len; i++) {
      body += (char)data[i];
    }
    
    String pin = "";
    int pinPos = body.indexOf("\"pin\":\"");
    if (pinPos != -1) {
      pinPos += 7;
      int pinEnd = body.indexOf("\"", pinPos);
      pin = body.substring(pinPos, pinEnd);
    }
    
    String storedPin = getRoomPin();
    
    if (storedPin == "" || storedPin == pin) {
      request->send(200, "application/json", "{\"valid\":true}");
    } else {
      request->send(200, "application/json", "{\"valid\":false}");
    }
  });

  server.on("/setroompin/", HTTP_POST, [](AsyncWebServerRequest * request) {}, NULL, [](AsyncWebServerRequest * request, uint8_t *data, size_t len, size_t index, size_t total) {
    String body = "";
    for (size_t i = 0; i < len; i++) {
      body += (char)data[i];
    }
    
    String token = "";
    int tokenPos = body.indexOf("\"token\":\"");
    if (tokenPos != -1) {
      tokenPos += 9;
      int tokenEnd = body.indexOf("\"", tokenPos);
      token = body.substring(tokenPos, tokenEnd);
    }
    
    String pin = "";
    int pinPos = body.indexOf("\"pin\":\"");
    if (pinPos != -1) {
      pinPos += 7;
      int pinEnd = body.indexOf("\"", pinPos);
      pin = body.substring(pinPos, pinEnd);
    }
    
    String account = isTokenValid(token, request);
    if (account == "invalid") {
      request->send(401, "application/json", "{\"status\":\"error\",\"message\":\"Unauthorized\"}");
      return;
    }
    
    saveRoomPin(pin);
    
    request->send(200, "application/json", "{\"status\":\"ok\"}");
  });

  server.on("/verifytoken/", HTTP_POST, [](AsyncWebServerRequest * request) {}, NULL, [](AsyncWebServerRequest * request, uint8_t *data, size_t len, size_t index, size_t total) {
    String body = "";
    for (size_t i = 0; i < len; i++) {
      body += (char)data[i];
    }

    String token = "";
    int tokenPos = body.indexOf("\"token\":\"");
    if (tokenPos != -1) {
      tokenPos += 9;
      int tokenEnd = body.indexOf("\"", tokenPos);
      token = body.substring(tokenPos, tokenEnd);
    }

    String account = isTokenValid(token, request);
    if (account != "invalid") {
      request->send(200, "application/json", "{\"valid\":true,\"account\":\"" + account + "\"}");
    } else {
      request->send(401, "application/json", "{\"valid\":false}");
    }
  });

  server.on("/login/", HTTP_POST, [](AsyncWebServerRequest * request) {}, NULL, [](AsyncWebServerRequest * request, uint8_t *data, size_t len, size_t index, size_t total) {
    String body = "";
    for (size_t i = 0; i < len; i++) {
      body += (char)data[i];
    }

    String username = "";
    String password = "";

    int userPos = body.indexOf("\"username\":\"");
    if (userPos != -1) {
      userPos += 12;
      int userEnd = body.indexOf("\"", userPos);
      username = body.substring(userPos, userEnd);
    }

    int passPos = body.indexOf("\"password\":\"");
    if (passPos != -1) {
      passPos += 12;
      int passEnd = body.indexOf("\"", passPos);
      password = body.substring(passPos, passEnd);
    }

    String adminUser = readFile("/configs/username.txt");
    String adminPass = readFile("/configs/password.txt");
    adminUser.trim();
    adminPass.trim();

    if (username == adminUser && password == adminPass) {
      String token = generateToken();
      saveToken(token, username, request);
      request->send(200, "application/json", "{\"status\":\"ok\",\"token\":\"" + token + "\"}");
    } else {
      request->send(401, "application/json", "{\"status\":\"error\",\"message\":\"Invalid credentials\"}");
    }
  });

  server.on("/changename/", HTTP_POST, [](AsyncWebServerRequest * request) {}, NULL, [](AsyncWebServerRequest * request, uint8_t *data, size_t len, size_t index, size_t total) {
    String body = "";
    for (size_t i = 0; i < len; i++) {
      body += (char)data[i];
    }

    String token = "";
    int tokenPos = body.indexOf("\"token\":\"");
    if (tokenPos != -1) {
      tokenPos += 9;
      int tokenEnd = body.indexOf("\"", tokenPos);
      token = body.substring(tokenPos, tokenEnd);
    }

    String newName = "";
    int namePos = body.indexOf("\"name\":\"");
    if (namePos != -1) {
      namePos += 8;
      int nameEnd = body.indexOf("\"", namePos);
      newName = body.substring(namePos, nameEnd);
    }

    String account = isTokenValid(token, request);
    if (account == "invalid") {
      request->send(401, "application/json", "{\"status\":\"error\",\"message\":\"Unauthorized\"}");
      return;
    }

    if (newName != "") {
      writeFile("/configs/name.txt", newName);
      request->send(200, "application/json", "{\"status\":\"ok\",\"name\":\"" + newName + "\"}");
    } else {
      request->send(400, "application/json", "{\"status\":\"error\",\"message\":\"Invalid name\"}");
    }
  });

  server.on("/getapname/", HTTP_GET, [](AsyncWebServerRequest * request) {
    String apName = readFile("/configs/ap.txt");
    if (apName == "") apName = "Chatfy-ESP";
    request->send(200, "application/json", "{\"apname\":\"" + apName + "\"}");
  });

  server.on("/changeap/", HTTP_POST, [](AsyncWebServerRequest * request) {}, NULL, [](AsyncWebServerRequest * request, uint8_t *data, size_t len, size_t index, size_t total) {
    String body = "";
    for (size_t i = 0; i < len; i++) {
      body += (char)data[i];
    }

    String token = "";
    int tokenPos = body.indexOf("\"token\":\"");
    if (tokenPos != -1) {
      tokenPos += 9;
      int tokenEnd = body.indexOf("\"", tokenPos);
      token = body.substring(tokenPos, tokenEnd);
    }

    String newApName = "";
    int apPos = body.indexOf("\"apname\":\"");
    if (apPos != -1) {
      apPos += 10;
      int apEnd = body.indexOf("\"", apPos);
      newApName = body.substring(apPos, apEnd);
    }

    String account = isTokenValid(token, request);
    if (account == "invalid") {
      request->send(401, "application/json", "{\"status\":\"error\",\"message\":\"Unauthorized\"}");
      return;
    }

    if (newApName != "") {
      writeFile("/configs/ap.txt", newApName);
      request->send(200, "application/json", "{\"status\":\"ok\"}");
    } else {
      request->send(400, "application/json", "{\"status\":\"error\",\"message\":\"Invalid AP name\"}");
    }
  });

  server.on("/changepass/", HTTP_POST, [](AsyncWebServerRequest * request) {}, NULL, [](AsyncWebServerRequest * request, uint8_t *data, size_t len, size_t index, size_t total) {
    String body = "";
    for (size_t i = 0; i < len; i++) {
      body += (char)data[i];
    }

    String token = "";
    int tokenPos = body.indexOf("\"token\":\"");
    if (tokenPos != -1) {
      tokenPos += 9;
      int tokenEnd = body.indexOf("\"", tokenPos);
      token = body.substring(tokenPos, tokenEnd);
    }

    String newPassword = "";
    int passPos = body.indexOf("\"password\":\"");
    if (passPos != -1) {
      passPos += 12;
      int passEnd = body.indexOf("\"", passPos);
      newPassword = body.substring(passPos, passEnd);
    }

    String account = isTokenValid(token, request);
    if (account == "invalid") {
      request->send(401, "application/json", "{\"status\":\"error\",\"message\":\"Unauthorized\"}");
      return;
    }

    if (newPassword != "") {
      writeFile("/configs/password.txt", newPassword);
      request->send(200, "application/json", "{\"status\":\"ok\"}");
    } else {
      request->send(400, "application/json", "{\"status\":\"error\",\"message\":\"Invalid password\"}");
    }
  });

  server.on("/delete/", HTTP_POST, [](AsyncWebServerRequest * request) {}, NULL, [](AsyncWebServerRequest * request, uint8_t *data, size_t len, size_t index, size_t total) {
    String body = "";
    for (size_t i = 0; i < len; i++) {
      body += (char)data[i];
    }

    String token = "";
    int tokenPos = body.indexOf("\"token\":\"");
    if (tokenPos != -1) {
      tokenPos += 9;
      int tokenEnd = body.indexOf("\"", tokenPos);
      token = body.substring(tokenPos, tokenEnd);
    }

    int messageId = 0;
    int idPos = body.indexOf("\"id\":");
    if (idPos != -1) {
      idPos += 5;
      int idEnd = body.indexOf(",", idPos);
      if (idEnd == -1) idEnd = body.indexOf("}", idPos);
      messageId = body.substring(idPos, idEnd).toInt();
    }

    String account = isTokenValid(token, request);
    if (account == "invalid") {
      request->send(401, "application/json", "{\"status\":\"error\",\"message\":\"Unauthorized\"}");
      return;
    }

    if (messageId > 0) {
      String filePath = "/messages/" + String(messageId) + ".txt";
      if (LittleFS.exists(filePath)) {
        LittleFS.remove(filePath);
        request->send(200, "application/json", "{\"status\":\"ok\"}");
      } else {
        request->send(404, "application/json", "{\"status\":\"error\",\"message\":\"Message not found\"}");
      }
    } else {
      request->send(400, "application/json", "{\"status\":\"error\",\"message\":\"Invalid ID\"}");
    }
  });

  server.begin();
  dnsServer.start(53, "*", WiFi.softAPIP());
}

void loop() {
  dnsServer.processNextRequest();
  
  static uint32_t lastCleanup = 0;
  uint32_t now = millis();
  if (now - lastCleanup > 2000) {
    cleanupTypingUsers();
    lastCleanup = now;
  }
  
  delay(100);
}
