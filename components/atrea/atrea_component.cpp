// pokusna verze pro CP 08

#include "atrea_component.h"
#include "esphome/core/log.h"
#include <cstring>
#include <cstdio>
     
#define MODE_RV         "Rovnotlaké větrání"
#define MODE_CV         "Cirkulační větrání"
#define MODE_CZ         "Cirkulace závislá"
#define MODE_C          "Cirkulace"
#define MODE_PV         "Přetlakové větrání"
#define MODE_CH         "Chlazení"
#define MODE_CHV        "Chlazení a větrání"
#define MODE_OFF        "Vypnuto"

#define INTENSITY_OFF   "Vypnuto"
#define INTENSITY_MED   "Střední"
#define INTENSITY_MAX   "Maximální"
     
namespace esphome {
namespace atrea {

static const char *const TAG = "atrea";

// Helper functions for interpreting known byte positions
const char* get_cp08_mode_string(uint8_t byte12, uint8_t byte13) {
  static char mode_str[80];
  
  if (byte12 == 0x00 && byte13 == 0x00) {
    snprintf(mode_str, sizeof(mode_str), "Periodické větrání (aktivní/neaktivní) (0x%02X 0x%02X)", byte12, byte13);
  } else if (byte12 == 0x00 && byte13 == 0x14) {
    snprintf(mode_str, sizeof(mode_str), "Náběh (0x%02X 0x%02X)", byte12, byte13);
  } else if (byte12 == 0x00 && byte13 == 0x01) {
    snprintf(mode_str, sizeof(mode_str), "Větrání (0x%02X 0x%02X)", byte12, byte13);
  } else if (byte12 == 0x40 && byte13 == 0x01) {
    snprintf(mode_str, sizeof(mode_str), "Větrání s topením (0x%02X 0x%02X)", byte12, byte13);
  } else if (byte12 == 0x40 && byte13 == 0x00) {
    snprintf(mode_str, sizeof(mode_str), "Periodické větrání (aktivní/neaktivní) s topením (0x%02X 0x%02X)", byte12, byte13);
  } else if (byte12 == 0x01 && byte13 == 0x05) {
    snprintf(mode_str, sizeof(mode_str), "Jednotka větrá (0x%02X 0x%02X)", byte12, byte13);
  } else if (byte12 == 0x01 && byte13 == 0x00) {
    snprintf(mode_str, sizeof(mode_str), "Periodické (0x%02X 0x%02X)", byte12, byte13);
  } else if (byte12 == 0x01 && byte13 == 0x04) {
    snprintf(mode_str, sizeof(mode_str), "Periodické (0x%02X 0x%02X)", byte12, byte13);
  } else if (byte12 == 0x01 && byte13 == 0x07) {
    snprintf(mode_str, sizeof(mode_str), "Periodické (0x%02X 0x%02X)", byte12, byte13);
  } else if (byte12 == 0x20 && byte13 == 0x0A) {
    snprintf(mode_str, sizeof(mode_str), "IN1 (0x%02X 0x%02X)", byte12, byte13);
  } else if (byte12 == 0x20 && byte13 == 0x0B) {
    snprintf(mode_str, sizeof(mode_str), "IN2 (0x%02X 0x%02X)", byte12, byte13);
  } else if (byte12 == 0x20 && byte13 == 0x14) {
    snprintf(mode_str, sizeof(mode_str), "D4 (Náběh) (0x%02X 0x%02X)", byte12, byte13);
  } else if (byte12 == 0x20 && byte13 == 0x0F) {
    snprintf(mode_str, sizeof(mode_str), "D4 (aktivní) (0x%02X 0x%02X)", byte12, byte13);
  } else if (byte12 == 0x60 && byte13 == 0x0A) {
    snprintf(mode_str, sizeof(mode_str), "IN1 s topením (0x%02X 0x%02X)", byte12, byte13);
  } else if (byte12 == 0x60 && byte13 == 0x0B) {
    snprintf(mode_str, sizeof(mode_str), "IN2 s topením (0x%02X 0x%02X)", byte12, byte13);
  } else if (byte12 == 0x60 && byte13 == 0x0F) {
    snprintf(mode_str, sizeof(mode_str), "D4 s topením (0x%02X 0x%02X)", byte12, byte13);
  } else if (byte12 == 0x00 && byte13 == 0x15) {
    snprintf(mode_str, sizeof(mode_str), "Doběh (0x%02X 0x%02X)", byte12, byte13);
  } else {
    snprintf(mode_str, sizeof(mode_str), "Neznámý (0x%02X 0x%02X)", byte12, byte13);
  }
  return mode_str;
}

const char* get_cp08_volume_string(uint8_t byte14) {
  // Byte14 je index do fixního seznamu hodnot objemu
  // 00=Vyp, 01=30, 02=50, 03=65, 04=80, 05=95, 06=110, 07=125, 08=140, 09=155, 0A=170, 0B=185, 0C=200, 0D=215, 0E=230 m³
  static const uint16_t volume_lookup[] = {
    0,    // 00 = Vyp (vypnuto)
    30,   // 01 = 30 m³
    50,   // 02 = 50 m³
    65,   // 03 = 65 m³
    80,   // 04 = 80 m³
    95,   // 05 = 95 m³
    110,  // 06 = 110 m³
    125,  // 07 = 125 m³
    140,  // 08 = 140 m³
    155,  // 09 = 155 m³
    170,  // 0A = 170 m³
    185,  // 0B = 185 m³
    200,  // 0C = 200 m³
    215,  // 0D = 215 m³
    230   // 0E = 230 m³
  };
  
  static char volume_str[40];
  
  if (byte14 == 0x00) {
    snprintf(volume_str, sizeof(volume_str), "%d - Vyp", byte14);
  } else if (byte14 >= 0x01 && byte14 <= 0x0E) {
    snprintf(volume_str, sizeof(volume_str), "%d - %d m³", byte14, volume_lookup[byte14]);
  } else {
    snprintf(volume_str, sizeof(volume_str), "%d - neznámý index (0x%02X)", byte14, byte14);
  }
  return volume_str;
}

float get_cp08_volume_numeric(uint8_t byte14) {
  // Byte14 je index do fixního seznamu hodnot objemu
  // 00=Vyp, 01=30, 02=50, 03=65, 04=80, 05=95, 06=110, 07=125, 08=140, 09=155, 0A=170, 0B=185, 0C=200, 0D=215, 0E=230 m³
  static const uint16_t volume_lookup[] = {
    0,    // 00 = Vyp (vypnuto)
    30,   // 01 = 30 m³
    50,   // 02 = 50 m³
    65,   // 03 = 65 m³
    80,   // 04 = 80 m³
    95,   // 05 = 95 m³
    110,  // 06 = 110 m³
    125,  // 07 = 125 m³
    140,  // 08 = 140 m³
    155,  // 09 = 155 m³
    170,  // 0A = 170 m³
    185,  // 0B = 185 m³
    200,  // 0C = 200 m³
    215,  // 0D = 215 m³
    230   // 0E = 230 m³
  };
  
  if (byte14 == 0x00) {
    return 0.0f;
  } else if (byte14 >= 0x01 && byte14 <= 0x0E) {
    return static_cast<float>(volume_lookup[byte14]);
  } else {
    return 0.0f;  // Neznámý index - vracíme 0
  }
}

const char* get_atrea_mode_string(uint8_t byte6, uint8_t byte7) {
  if (byte6 == 0x08 && byte7 == 0x00) {
    return "Periodický";
  } else if (byte6 == 0x05 && byte7 == 0x01) {
    return "Větrání";
  } else if (byte6 == 0x05 && byte7 == 0x00) {
    return "Periodický (05 00)";
  } else {
    static char mode_str[30];
    snprintf(mode_str, sizeof(mode_str), "Neznámý (0x%02X 0x%02X)", byte6, byte7);
    return mode_str;
  }
}

// 1. Samotný výpočet CRC-16 (Modbus)
uint16_t calculate_crc16_modbus(const uint8_t *data, size_t length)
{
    uint16_t crc = 0xFFFF; // Počáteční hodnota
    
    for (size_t i = 0; i < length; i++) {
        crc ^= data[i]; // XOR s aktuálním bajtem
        
        for (int j = 0; j < 8; j++) { // Pro každý bit
            if (crc & 0x0001)
                crc = (crc >> 1) ^ 0xA001;
            else
                crc >>= 1;
        }
    }
    return crc;
}

uint8_t AtreaComponent::crc16(uint8_t *addr, int total_length)
{
    // Paket musí mít alespoň 3 bajty (data + 2 bajty CRC), jinak je nesmyslný
    if (total_length < 3)
        return false;

    // Vypočítáme CRC ze "zprávy" (bez posledních dvou bajtů)
    uint16_t calculated_crc = calculate_crc16_modbus(addr, total_length - 2);
    // Získáme CRC, které přišlo v paketu
    uint16_t received_crc = (uint16_t)addr[total_length - 2] | ((uint16_t)addr[total_length - 1] << 8);

    return (calculated_crc == received_crc);
}

int AtreaComponent::read_packet(int readch, uint8_t *buffer) {
  static int pos = 0;

  if (pos >= BUFFER_SIZE && readch == 0x01)
    pos = 0;

   if (pos < BUFFER_SIZE) {
    buffer[pos++] = readch;
    if (pos == BUFFER_SIZE)
      return crc16(buffer, 21);
  }
  return 0;
}

void AtreaComponent::setup() {
  ESP_LOGI(TAG, "Atrea component initialized");
}

void AtreaComponent::loop() {
  static uint8_t buffer[BUFFER_SIZE];
  static uint32_t packet_time_esp = 0;
  uint32_t ms = millis();

/*  static int modpos = 0;
  uint8_t modpacket[] = {
      0x01, 0x17, 0x00, 0x00, 0x00, 0x08, 0x00, 0x10, 0x00, 0x04, 
      0x08, 0x00, 0x20, 0x0B, 0x05, 0x02, 0x00, 0x00, 0x00, 0xAF, 0x4B,
      0x01, 0x17, 0x10, 0x01, 0x56, 0x01, 0x31, 0x00, 0x05, 0x1D,
      0x00, 0x02, 0xDB, 0x20, 0x03, 0x1E, 0x31, 0x14, 0x00, 0x85, 0x43
  };
*/
  if (this == nullptr)
    return;

  // Check for communication timeout
//  if (ms - last_packet_time > 60000 && last_packet_time > 0) {
//    ESP_LOGW(TAG, "No data received from Atrea for 60 seconds");
//    last_packet_time = 0;
//  }

  // Generate ESP packet for Atrea
//  if (ms > (packet_time_cp + TIMEOUT_CP07) && ms > (packet_time_esp + 2000)) {  // 8s bez paketu CP07 (start nebo vypadek) a pak co 2s
//    generate_esp_packet();
//    packet_time_esp = ms;
//  }

  // Read incoming data
  while (available()) {
  //       if (read_packet(modpacket[modpos], buffer))
  
    if (read_packet(read(), buffer)) {
//      last_packet_time = ms; // Update last received timestamp
      
  //    if (memcmp(buffer, esp_data, BUFFER_SIZE) != 0) {  // not echo of sent data
  //      if ((buffer[0] == 0x01 && buffer[1] == 0x17)) {
          if (buffer[2] == 0) {  // CP-08 packet
            ESP_LOGD(TAG, "CP-08: %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X  %02X %02X", 
              buffer[0], buffer[1], buffer[2], buffer[3], buffer[4], buffer[5], buffer[6], buffer[7], buffer[8], buffer[9],
              buffer[10],buffer[11],buffer[12],buffer[13],buffer[14],buffer[15],buffer[16],buffer[17],buffer[18],buffer[19],buffer[20]);
            
            // Interpretované hodnoty z CP-08 - vizuálně oddělené
            bool heating_active = (buffer[12] & 0x40) == 0x40;
            ESP_LOGD(TAG, ">>> CP-08: Režim=[%s] (byte12=0x%02X byte13=0x%02X) | Objem=[%s] (byte14=0x%02X) | Topení=[%s]", 
              get_cp08_mode_string(buffer[12], buffer[13]),
              buffer[12], buffer[13],
              get_cp08_volume_string(buffer[14]),
              buffer[14],
              heating_active ? "Zapnuto" : "Vypnuto");

            // Aktualizace senzorů pro Home Assistant
            if (cp08_mode_ != nullptr) {
              cp08_mode_->publish_state(get_cp08_mode_string(buffer[12], buffer[13]));
            }
            if (cp08_volume_ != nullptr) {
              cp08_volume_->publish_state(get_cp08_volume_numeric(buffer[14]));
            }
            if (cp08_volume_index_ != nullptr) {
              cp08_volume_index_->publish_state(static_cast<float>(buffer[14]));
            }
            // Topení: byte 12 = 0x60 indikuje aktivní topení (bit 6 = 0x40)
            if (cp08_heating_ != nullptr) {
              cp08_heating_->publish_state(heating_active);
            }

//            packet_time_cp = ms;
/*            if (cp_data_01[1] == 0 && cp_data_01[2] == 1) { // CP01
              if (cp_data_01[9] != buffer[9])
                update_time_cp = ms;
              memcpy(cp_data_01, buffer, BUFFER_SIZE);
            }*/ 
            break;
          } else if (buffer[2] == 0x10) {  // Atrea packet
            // Atrea pakety - pouze raw hex (bez interpretace, zaměřujeme se na CP-08)
            ESP_LOGD(TAG, "Atrea: %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X  %02X %02X", 
              buffer[0], buffer[1], buffer[2], buffer[3], buffer[4], buffer[5], buffer[6], buffer[7], buffer[8], buffer[9],
              buffer[10],buffer[11],buffer[12],buffer[13],buffer[14],buffer[15],buffer[16],buffer[17],buffer[18],buffer[19],buffer[20]);
            
            // Nastavená teplota topení: Byte 9 obsahuje teplotu × 2 v hex
            if (cp08_temperature_setpoint_ != nullptr) {
              float temperature = static_cast<float>(buffer[9]) / 2.0f;
              cp08_temperature_setpoint_->publish_state(temperature);
            }
            
            break;
          } else {  // CP07 packet
  // Atrea packet
            ESP_LOGD(TAG, "?????: %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X  %02X %02X", 
              buffer[0], buffer[1], buffer[2], buffer[3], buffer[4], buffer[5], buffer[6], buffer[7], buffer[8], buffer[9],
              buffer[10],buffer[11],buffer[12],buffer[13],buffer[14],buffer[15],buffer[16],buffer[17],buffer[18],buffer[19],buffer[20]);
            break;
          }
        //update();
  //    }
    }
//    if (++modpos >= sizeof(modpacket))
//      modpos = 0;
  }
}

}  // namespace atrea
}  // namespace esphome
