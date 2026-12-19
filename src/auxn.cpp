#include "auxn.h"
#include "auxn_pool.h"
#include "can_monitor.h"
#include "aux_label_protocol.h"

#include <memory>
#include <vector>

#include "isobus/hardware_integration/can_hardware_interface.hpp"
#include "isobus/hardware_integration/can_hardware_plugin.hpp"
#include "isobus/isobus/can_internal_control_function.hpp"
#include "isobus/isobus/can_network_manager.hpp"
#include "isobus/isobus/can_parameter_group_number_request_protocol.hpp"
#include "isobus/isobus/can_partnered_control_function.hpp"
#include "isobus/isobus/can_stack_logger.hpp"
#include "isobus/isobus/isobus_virtual_terminal_client.hpp"
#include "isobus/utility/iop_file_interface.hpp"

// =============================================================
//  CAN híd: AgIsoStack <-> can_monitor (a TWAI driver egyetlen tulajdonosa)
// =============================================================
// Fogadás: a can_monitor RX hookja egy gyűrűbe teszi a frame-eket, a read_frame() innen olvas.
// Küldés: canSend(), legalább 2 ms szünettel (a referencia joystickon ez kellett, hogy a
// pool feltöltés közben ne legyen bus-off). Ha nem fér a TWAI sorába, false -> a stack újrapróbálja.
class BusBridgePlugin : public isobus::CANHardwarePlugin {
 public:
  std::string get_name() const override { return "can_monitor bridge"; }
  bool get_is_valid() const override { return true; }
  void close() override {}
  void open() override {}

  bool read_frame(isobus::CANMessageFrame& f) override {
    if (head_ == tail_) return false;
    const Rx& r = ring_[tail_];
    tail_ = (tail_ + 1) % RING;
    f.timestamp_us = r.t;
    f.identifier = r.id;
    f.dataLength = r.len;
    f.isExtendedFrame = true;
    f.channel = 0;
    memcpy(f.data, r.d, 8);
    return true;
  }

  bool write_frame(const isobus::CANMessageFrame& f) override {
    uint32_t now = micros();
    if (now - lastTx_ < MIN_TX_GAP_US) return false;
    if (!canSend(f.identifier, f.data, f.dataLength)) return false;
    lastTx_ = now;
    return true;
  }

  void push(uint32_t id, const uint8_t* d, uint8_t len) {
    uint16_t next = (head_ + 1) % RING;
    if (next == tail_) { overflow++; return; }   // tele: eldobjuk (logoljuk)
    Rx& r = ring_[head_];
    r.t = micros();
    r.id = id;
    r.len = len > 8 ? 8 : len;
    memset(r.d, 0, 8);
    memcpy(r.d, d, r.len);
    head_ = next;
  }
  bool pending() const { return head_ != tail_; }
  uint32_t overflow = 0;

 private:
  struct Rx { uint64_t t; uint32_t id; uint8_t len; uint8_t d[8]; };
  static constexpr uint16_t RING = 128;
  static constexpr uint32_t MIN_TX_GAP_US = 2000;
  Rx ring_[RING];
  volatile uint16_t head_ = 0, tail_ = 0;
  uint32_t lastTx_ = 0;
};

// A VT kliens védett állapotainak (state, bemenetek engedélyezése) kiolvasásához
class TouchVtClient : public isobus::VirtualTerminalClient {
 public:
  using isobus::VirtualTerminalClient::VirtualTerminalClient;
  StateMachineState vtState() const { return state; }
  bool inputEnabled(uint16_t id) const {
    auto it = ourAuxiliaryInputs.find(id);
    return it != ourAuxiliaryInputs.end() && it->second.enabled;
  }
};

class SerialLogger : public isobus::CANStackLogger {
 public:
  void sink_CAN_stack_log(LoggingLevel level, const std::string& text) override {
    if (level >= LoggingLevel::Info) Serial.printf("[AUX-N stack] %s\n", text.c_str());
  }
};

// =============================================================
//  Állapot
// =============================================================
static std::shared_ptr<BusBridgePlugin> s_plugin;
static std::shared_ptr<isobus::InternalControlFunction> s_ecu;
static std::shared_ptr<isobus::PartneredControlFunction> s_vtPartner;
static std::shared_ptr<TouchVtClient> s_vt;
static SerialLogger s_logger;
static AuxnStatus s_st;
static bool s_running = false;

// gombok: 0 felengedve, 1 lenyomva (első 200 ms), 2 tartva
static constexpr uint32_t HELD_AFTER_MS = 200;
struct InputState { uint8_t value = 0; uint16_t transitions = 0; uint32_t pressedAt = 0; };
static InputState s_in[AUXN_NUM_INPUTS];
static int8_t s_active = -1;
// a VT maszkon a B1..B8 mezők utoljára elküldött háttérszíne (0xFF = ismeretlen -> újraküldés)
static uint8_t s_boxCol[AUXN_NUM_INPUTS];
static void resetBoxes() { memset(s_boxCol, 0xFF, sizeof(s_boxCol)); }

static uint16_t inputId(uint8_t i) { return AUXN_AUX_BASE + i; }

// funkció címkék a gépektől (a saját címünkre szólók)
static AuxnLabel s_label[AUXN_NUM_INPUTS];
static uint32_t s_labelVer = 0;
static uint8_t s_labelAddr = 0xFE;   // a címkék ehhez a saját címhez tartoznak

static void clearLabels() {
  bool any = false;
  for (auto& l : s_label) { any |= l.valid; l = AuxnLabel(); }
  if (any) s_labelVer++;
}

static void onLabelFrame(uint32_t id, const uint8_t* d, uint8_t len) {
  auxl_label_t m;
  if (!auxl_decode(d, len, &m)) return;
  if (!s_ecu || !s_ecu->get_address_valid() || m.input_addr != s_ecu->get_address()) return;
  if (m.input_obj < AUXN_AUX_BASE || m.input_obj >= AUXN_AUX_BASE + AUXN_NUM_INPUTS) return;
  AuxnLabel& l = s_label[m.input_obj - AUXN_AUX_BASE];
  const uint8_t src = (uint8_t)(id & 0xFF);
  if (m.msg == AUXL_MSG_CLEAR) {
    if (l.valid && l.src == src) { l = AuxnLabel(); s_labelVer++; }
    return;
  }
  // Két gép ugyanarra a gombra: az első marad, amíg az nem töröl vagy le nem jár (nem villog felváltva).
  // (A terminál engedi, hogy egy gomb két gép funkcióját is vezérelje; régi gép-firmware a már átrendelt
  // gombot is küldhette.) A gép a saját sorát CLEAR-rel adja fel, ekkor a másik átveheti.
  if (l.valid && l.src != src && millis() - l.lastMs < AUXL_EXPIRE_MS) {
    static uint32_t lastLog = 0;
    if (millis() - lastLog > 5000) {
      lastLog = millis();
      Serial.printf("[AUX-N] B%u: ütközés - a 0x%02X és a 0x%02X gép is címkét küld, a 0x%02X marad\n",
                    m.input_obj - AUXN_AUX_BASE + 1, l.src, src, l.src);
    }
    return;
  }
  bool changed = !l.valid || l.cat != m.catalog || l.flags != m.flags || l.state != m.state || l.src != src;
  l.valid = true;
  l.cat = m.catalog;
  l.flags = m.flags;
  l.state = m.state;
  l.src = src;
  l.lastMs = millis();
  if (changed) {
    s_labelVer++;
    Serial.printf("[AUX-N] címke B%u: katalógus %u, állapot %u (gép 0x%02X)\n", m.input_obj - AUXN_AUX_BASE + 1,
                  m.catalog, m.state, src);
  }
}

static void sendInput(uint8_t i) {
  if (!s_vt) return;
  s_vt->update_auxiliary_input(inputId(i), s_in[i].value, s_in[i].transitions);
}

// Address Claim kérésre csak a claimmel válaszolunk, ACK/NACK nélkül (ISO 11783-5; a referencia szerint)
static bool onAddressClaimRequest(std::uint32_t, std::shared_ptr<isobus::ControlFunction>, bool& acknowledge,
                                  isobus::AcknowledgementType&, void*) {
  acknowledge = false;
  return true;
}

void auxnBegin() {
  if (s_running) return;
  isobus::CANStackLogger::set_can_stack_logger_sink(&s_logger);
  isobus::CANStackLogger::set_log_level(isobus::CANStackLogger::LoggingLevel::Info);

  s_plugin = std::make_shared<BusBridgePlugin>();
  isobus::CANHardwareInterface::set_number_of_can_channels(1);
  isobus::CANHardwareInterface::assign_can_channel_frame_handler(0, s_plugin);
  if (!isobus::CANHardwareInterface::start(false)) {
    Serial.println("[AUX-N] CAN interfész indítás HIBA");
  }

  // NAME: IG 2 (mezőgazdaság), eszközosztály 0, funkció 129 (kezelőszerv, gépspecifikus),
  // gyártókód 1407 (az AgIsoStack példák kódja, mint a referencia joystickon).
  // Identity: a MAC alsó 21 bitje, így két joystick sem ütközik, és állandó (a VT a
  // hozzárendeléseket a NAME + bemenet azonosító szerint tárolja).
  uint64_t mac = ESP.getEfuseMac();
  uint32_t identity = (uint32_t)((mac >> 24) & 0x1FFFFF);   // az efuse MAC utolsó 3 bájtja
  if (identity < 0x100) identity |= 0x100;                  // ne essen a referencia joystick 1/2-jére
  isobus::NAME name(0);
  name.set_arbitrary_address_capable(true);
  name.set_industry_group(2);
  name.set_device_class(0);
  name.set_device_class_instance(0);
  name.set_function_code(129);
  name.set_function_instance(0);
  name.set_ecu_instance(0);
  name.set_manufacturer_code(1407);
  name.set_identity_number(identity);

  const isobus::NAMEFilter vtFilter(isobus::NAME::NAMEParameters::FunctionCode,
                                    static_cast<std::uint8_t>(isobus::NAME::Function::VirtualTerminal));
  const std::vector<isobus::NAMEFilter> vtFilters = {vtFilter};
  s_ecu = isobus::CANNetworkManager::CANNetwork.create_internal_control_function(name, 0, 0x91);
  s_vtPartner = isobus::CANNetworkManager::CANNetwork.create_partnered_control_function(0, vtFilters);
  if (auto req = s_ecu->get_pgn_request_protocol().lock()) {
    req->register_pgn_request_callback(static_cast<std::uint32_t>(isobus::CANLibParameterGroupNumber::AddressClaim),
                                       onAddressClaimRequest, nullptr);
  }

  s_vt = std::make_shared<TouchVtClient>(s_vtPartner, s_ecu);
  // A verzió a pool tartalmának hash-e: ha változik a pool, a VT újra letölti; ha nem, a tároltat tölti be.
  s_vt->set_object_pool(0, AUXN_POOL, sizeof(AUXN_POOL),
                        isobus::IOPFileInterface::hash_object_pool_to_version(AUXN_POOL, sizeof(AUXN_POOL)));
  for (uint8_t i = 0; i < AUXN_NUM_INPUTS; i++) s_vt->add_auxiliary_input_object_id(inputId(i));
  s_vt->set_auxiliary_input_model_identification_code(1);
  s_vt->initialize(false);   // Arduino alatt nincs szál: az update()-et a loop hívja
  s_running = true;
  resetBoxes();
  s_st.state = AuxnState::Claiming;
  Serial.printf("[AUX-N] indul: identity 0x%06lX, kívánt cím 0x91, pool %u bájt\n", (unsigned long)identity,
                (unsigned)sizeof(AUXN_POOL));
}

void auxnHandleFrame(uint32_t id, const uint8_t* d, uint8_t len) {
  if (!s_running || !s_plugin) return;
  s_plugin->push(id, d, len);
  if (auxl_is_label_id(id)) onLabelFrame(id, d, len);
}

static AuxnState mapState() {
  using S = isobus::VirtualTerminalClient::StateMachineState;
  if (!s_ecu || !s_ecu->get_address_valid()) return AuxnState::Claiming;
  switch (s_vt->vtState()) {
    case S::Disconnected:
    case S::WaitForPartnerVTStatusMessage: return AuxnState::WaitVt;
    case S::UploadObjectPool:
    case S::SendEndOfObjectPool:
    case S::WaitForEndOfObjectPoolResponse: return AuxnState::Uploading;
    case S::Connected: return AuxnState::Connected;
    case S::Failed: return AuxnState::Failed;
    default: return AuxnState::Connecting;
  }
}

void auxnUpdate() {
  if (!s_running) return;
  // beérkezett frame-ek feldolgozása (az update() hívásonként egyet olvas be), majd a stack és a VT kliens
  uint8_t guard = 0;
  do {
    isobus::CANHardwareInterface::update();
  } while (s_plugin->pending() && ++guard < 64);
  s_vt->update();
  isobus::CANHardwareInterface::update();   // a VT kliens által sorba tett frame-ek kiküldése

  // tartott gomb: 200 ms után "tartva" (2); a (javított) könyvtár 200 ms-enként ismétli
  uint32_t now = millis();
  if (s_active >= 0) {
    InputState& in = s_in[s_active];
    if (in.value == 1 && now - in.pressedAt >= HELD_AFTER_MS) in.value = 2;
    sendInput((uint8_t)s_active);
  }

  AuxnState ns = mapState();
  if (ns != s_st.state) {
    Serial.printf("[AUX-N] állapot: %s -> %s\n", auxnStateText(s_st.state, true), auxnStateText(ns, true));
    if (s_st.state == AuxnState::Connected && ns != AuxnState::Connected) auxnSetKey(-1);   // kapcsolat vesztés: elenged
    resetBoxes();   // (újra)kapcsolódáskor minden mezőt újraküldünk
    s_st.state = ns;
  }
  s_st.addr = s_ecu->get_address_valid() ? s_ecu->get_address() : 0xFE;
  // címkék: új saját cím -> a régiek érvénytelenek; frissítés nélkül lejárnak (a gép eltűnt)
  if (s_st.addr != s_labelAddr) { s_labelAddr = s_st.addr; clearLabels(); }
  for (auto& l : s_label)
    if (l.valid && now - l.lastMs > AUXL_EXPIRE_MS) { l = AuxnLabel(); s_labelVer++; }
  s_st.vtAddr = (s_vtPartner && s_vtPartner->get_address_valid()) ? s_vtPartner->get_address() : 0xFE;
  uint8_t en = 0;
  for (uint8_t i = 0; i < AUXN_NUM_INPUTS; i++)
    if (s_vt->inputEnabled(inputId(i))) en |= (1u << i);
  if (en != s_st.enabled) Serial.printf("[AUX-N] engedélyezett bemenetek: 0x%02X\n", en);
  s_st.enabled = en;
  s_st.learn = s_vt->get_auxiliary_input_learn_mode_enabled();
  if (ns == AuxnState::Connected) {
    using V = isobus::VirtualTerminalClient::VTVersion;
    switch (s_vt->get_connected_vt_version()) {
      case V::Version3: s_st.vtVer = 3; break;
      case V::Version4: s_st.vtVer = 4; break;
      case V::Version5: s_st.vtVer = 5; break;
      case V::Version6: s_st.vtVer = 6; break;
      case V::Version2OrOlder: s_st.vtVer = 2; break;
      default: s_st.vtVer = 0; break;
    }
  }
  // élő állapot a VT maszkon: szürke = nincs hozzárendelve, zöld = hozzárendelve, sárga = lenyomva
  if (ns == AuxnState::Connected) {
    for (uint8_t i = 0; i < AUXN_NUM_INPUTS; i++) {
      uint8_t want = (s_active == (int8_t)i) ? AUXN_COL_PRESSED : ((en >> i) & 1) ? AUXN_COL_ASSIGNED : AUXN_COL_IDLE;
      if (want != s_boxCol[i] && s_vt->send_change_background_colour(AUXN_STATE_BASE + i, want)) s_boxCol[i] = want;
    }
  }
  static uint32_t lastOvf = 0;
  if (s_plugin->overflow != lastOvf) {
    lastOvf = s_plugin->overflow;
    Serial.printf("[AUX-N] RX gyűrű megtelt, eldobott frame-ek: %lu\n", (unsigned long)lastOvf);
  }
}

void auxnSetKey(int8_t k) {
  if (k >= (int8_t)AUXN_NUM_INPUTS) k = -1;
  if (k == s_active) return;
  uint32_t now = millis();
  if (s_active >= 0) {                 // előző elengedése
    InputState& in = s_in[s_active];
    in.value = 0;
    if (s_running) sendInput((uint8_t)s_active);
    Serial.printf("[AUX-N] B%d FEL\n", s_active + 1);
  }
  s_active = k;
  if (k >= 0) {
    InputState& in = s_in[k];
    in.value = 1;
    in.pressedAt = now;
    in.transitions++;
    if (s_running) sendInput((uint8_t)k);
    Serial.printf("[AUX-N] B%d LE%s\n", k + 1,
                  !s_running ? "" : (s_st.state != AuxnState::Connected ? "  (nincs VT kapcsolat)"
                                     : ((s_st.enabled >> k) & 1) ? "" : "  (nincs hozzárendelve)"));
  }
}

const AuxnStatus& auxnStatus() { return s_st; }
const AuxnLabel& auxnLabel(uint8_t i) {
  static const AuxnLabel none;
  return i < AUXN_NUM_INPUTS ? s_label[i] : none;
}
uint32_t auxnLabelsVersion() { return s_labelVer; }

const char* auxnStateText(AuxnState s, bool hu) {
  switch (s) {
    case AuxnState::Off:        return hu ? "ki" : "off";
    case AuxnState::Claiming:   return hu ? "címfoglalás" : "claiming";
    case AuxnState::WaitVt:     return hu ? "vár a VT-re" : "waiting for VT";
    case AuxnState::Connecting: return hu ? "bejelentkezés" : "logging in";
    case AuxnState::Uploading:  return hu ? "pool feltöltés" : "uploading pool";
    case AuxnState::Connected:  return hu ? "kapcsolódva" : "connected";
    case AuxnState::Failed:     return hu ? "VT hiba" : "VT failed";
  }
  return "?";
}
