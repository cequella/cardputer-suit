#include <ArduinoJson.h>
#include <LittleFS.h>
#include <M5Cardputer.h>
#include <vector>

struct Item {
  String name;
  bool checked;
};

std::vector<Item> shoppingList;
int cursorIdx = 0;
String inputBuffer = "";
int scrollOffset = 0;
const char *FILENAME = "/list.json";

void saveData() {
  File f = LittleFS.open(FILENAME, "w");
  if (!f)
    return;
  JsonDocument doc;
  JsonArray array = doc.to<JsonArray>();
  for (const auto &item : shoppingList) {
    JsonObject obj = array.add<JsonObject>();
    obj["n"] = item.name;
    obj["c"] = item.checked;
  }
  serializeJson(doc, f);
  f.close();
}

void loadData() {
  if (!LittleFS.exists(FILENAME))
    return;
  File f = LittleFS.open(FILENAME, "r");
  if (!f)
    return;
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, f);
  if (!err) {
    shoppingList.clear();
    for (JsonObject obj : doc.as<JsonArray>()) {
      shoppingList.push_back({obj["n"].as<String>(), obj["c"].as<bool>()});
    }
  }
  f.close();
}

void drawUI() {
  M5Cardputer.Display.fillScreen(BLACK);

  // Header
  M5Cardputer.Display.fillRect(0, 0, 240, 20, BLUE);
  M5Cardputer.Display.setTextColor(WHITE);
  M5Cardputer.Display.setTextSize(1.5);
  M5Cardputer.Display.drawCenterString("LISTA DE COMPRAS", 120, 3);

  // List Area
  int startY = 25;
  int lineHeight = 14;
  int maxVisible = 6;

  if (shoppingList.empty() && inputBuffer.length() == 0) {
    M5Cardputer.Display.setTextColor(DARKGREY);
    M5Cardputer.Display.drawCenterString("Vazia. Comece a digitar...", 120, 60);
  } else {
    for (int i = 0; i < maxVisible && (i + scrollOffset) < shoppingList.size();
         i++) {
      int idx = i + scrollOffset;
      int y = startY + (i * lineHeight);

      if (idx == cursorIdx) {
        M5Cardputer.Display.fillRect(2, y - 1, 236, lineHeight, DARKGREEN);
        M5Cardputer.Display.setTextColor(WHITE);
      } else {
        M5Cardputer.Display.setTextColor(shoppingList[idx].checked ? DARKGREY
                                                                   : WHITE);
      }

      String prefix = shoppingList[idx].checked ? "[X] " : "[ ] ";
      M5Cardputer.Display.drawString(prefix + shoppingList[idx].name, 5, y);
    }
  }

  // Input Field
  M5Cardputer.Display.fillRect(0, 110, 240, 25, DARKCYAN);
  M5Cardputer.Display.drawFastHLine(0, 110, 240, WHITE);
  M5Cardputer.Display.setTextColor(WHITE);

  if (inputBuffer.length() > 0) {
    M5Cardputer.Display.drawString("Novo: " + inputBuffer, 5, 115);
  } else {
    M5Cardputer.Display.setTextColor(LIGHTGREY);
    M5Cardputer.Display.drawString("Digite para adicionar...", 5, 115);
  }

  // Help text (small)
  M5Cardputer.Display.setTextSize(1);
  M5Cardputer.Display.setTextColor(ORANGE);
  M5Cardputer.Display.drawString("ENT: Add/Toggle | TAB: Limpar", 140, 100);
}

void setup() {
  auto cfg = M5.config();
  M5Cardputer.begin(cfg, true);
  M5Cardputer.Display.setRotation(1);

  if (!LittleFS.begin(true)) {
    Serial.println("LittleFS Mount Failed");
  } else {
    loadData();
  }
  drawUI();
}

void loop() {
  M5Cardputer.update();
  bool updated = false;

  if (M5Cardputer.Keyboard.isPressed()) {
    Keyboard_Class::KeysState status = M5Cardputer.Keyboard.keysState();

    bool isNavKey = false;
    // Navigation (Arrows)
    if (M5Cardputer.Keyboard.isKeyPressed(';')) { // UP
      if (cursorIdx > 0) cursorIdx--;
      isNavKey = true;
      updated = true;
    }
    if (M5Cardputer.Keyboard.isKeyPressed('.')) { // DOWN
      if (cursorIdx < (int)shoppingList.size() - 1) cursorIdx++;
      isNavKey = true;
      updated = true;
    }
    if (M5Cardputer.Keyboard.isKeyPressed(',')) isNavKey = true; // LEFT (Placeholder)
    if (M5Cardputer.Keyboard.isKeyPressed('/')) isNavKey = true; // RIGHT (Placeholder)

    // Special Keys
    if (M5Cardputer.Keyboard.isKeyPressed(KEY_ENTER)) {
      if (inputBuffer.length() > 0) {
        shoppingList.push_back({inputBuffer, false});
        inputBuffer = "";
        cursorIdx = shoppingList.size() - 1;
        saveData();
      } else if (!shoppingList.empty()) {
        shoppingList[cursorIdx].checked = !shoppingList[cursorIdx].checked;
        saveData();
      }
      updated = true;
    } else if (M5Cardputer.Keyboard.isKeyPressed(KEY_BACKSPACE)) {
      if (inputBuffer.length() > 0) {
        inputBuffer.remove(inputBuffer.length() - 1);
      } else if (!shoppingList.empty()) {
        shoppingList.erase(shoppingList.begin() + cursorIdx);
        if (cursorIdx >= (int)shoppingList.size())
          cursorIdx = max(0, (int)shoppingList.size() - 1);
        saveData();
      }
      updated = true;
    } else if (M5Cardputer.Keyboard.isKeyPressed(KEY_TAB)) {
      bool changed = false;
      for (int i = shoppingList.size() - 1; i >= 0; i--) {
        if (shoppingList[i].checked) {
          shoppingList.erase(shoppingList.begin() + i);
          changed = true;
        }
      }
      if (changed) {
        cursorIdx = 0;
        saveData();
        updated = true;
      }
    } else if (!isNavKey) {
      // Only type if it wasn't a navigation key
      for (auto c : status.word) {
        if (isprint(c) && c != ';' && c != '.' && c != ',' && c != '/') {
          inputBuffer += c;
          updated = true;
        }
      }
    }

    // Handle Scrolling
    if (cursorIdx < scrollOffset)
      scrollOffset = cursorIdx;
    if (cursorIdx >= scrollOffset + 6)
      scrollOffset = cursorIdx - 5;
  }

  if (updated) {
    drawUI();
    delay(120); // Basic debounce
  }
}
