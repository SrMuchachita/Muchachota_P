#ifndef MAIN_H
#define MAIN_H

#include <stdbool.h>
#include "lvgl.h"

/*Exponer tipo de dato a otros archivos*/
typedef enum
{
    HMI_REG_ONLINE_INDICATOR    = 0x00, // En linea
    HMI_REG_BLUETOOTH_INDICATOR = 0x01, // Ble activo
    HMI_REG_ANGLE_HEAD_CHANGED  = 0x02, // Angle servo1 cabeza
    HMI_REG_ANGLE_NECK_CHANGED  = 0x03, // Angle servo2 cuello
    HMI_REG_ROBOT_LED_CHANGED   = 0x04, // PWM LED robot
    HMI_REG_GIRO_AUTOMATICO     = 0x05, // Giro Automatico
    HMI_REG_START_DEMO          = 0x06, // Modo Demo
    HMI_REG_STOP_DEMO           = 0x07, // Stop Demo
    HMI_REG_ENCODER             = 0x08, // Encoder Value
    HMI_REG_CONSOLE_VOLTAGE     = 0x09, // Voltage Console
    HMI_REG_ROBOT_VOLTAGE       = 0x0A, // Voltage Robot
    HMI_REG_ANGLE_X             = 0x0B, // Angle x Robot
    HMI_REG_ANGLE_Y             = 0x0C, // Angle y Robot
    HMI_REG_BLUETOOTH_PASSWORD  = 0x0D, // Password BLE
    HMI_REG_ROBOT_SERIAL        = 0x0E, // Numero de serie del robot
    HMI_REG_CENTER              = 0x0F, // Centrado: bits[31:16]=cuello, bits[15:0]=cabeza
    HMI_REG_SRV1_LIMITS         = 0x10, // Limites servo1 cabeza: bits[31:16]=max, bits[15:0]=min
    HMI_REG_SRV2_LIMITS         = 0x11, // Limites servo2 cuello: bits[31:16]=max, bits[15:0]=min
    HMI_REG_JOY1                = 0x12, // Joystick 1: bits[31:16]=x, bits[15:0]=y
    HMI_REG_JOY2                = 0x13, // Joystick 2: bits[31:16]=x, bits[15:0]=y
    HMI_REG_BUTTONS             = 0x14, // Botones: bit1=J1, bit0=J2
    HMI_REG_PING                = 0x15, // HMI -> Consola: ping (value=1)
    HMI_REG_PONG                = 0x16, // Consola -> HMI: respuesta al ping (value=1)
    HMI_REG_P1                  = 0x17, // Joystick P1: un solo eje (0-4095), cada 200ms
    // 0x18 = CENTER_SRV3 (usado del lado de la placa de consola, no en el HMI)
    HMI_REG_SRV3_LIMITS         = 0x19, // Limites servo3: bits[31:16]=max, bits[15:0]=min
    HMI_REG_MOTOR               = 0x1A, // Motor: bits[31:16]=cmd, bits[15:0]=vel (0-1000)
    HMI_REG_SRV1_ANGLE          = 0x1B, // Angulo servo1 cabeza (0-270°)
    HMI_REG_SRV2_ANGLE          = 0x1C, // Angulo servo2 cuello (0-270°)
    HMI_REG_SRV3_ANGLE          = 0x1D, // Angulo servo3 (0-270°)
    HMI_REG_OTA_STATUS          = 0x1E, // Consola -> HMI: estado update consola (0-5)
    HMI_REG_FW_VERSION          = 0x1F, // Consola -> HMI: version FW consola: bits[23:16]=major,[15:8]=minor,[7:0]=patch (se manda 1 vez al boot)
    HMI_REG_WIFI_STATUS         = 0x20, // Consola -> HMI: 1 = conectado (tiene IP), 0 = desconectado/apagado
    HMI_REG_VIDEO_TECH          = 0x21, // Tecnologia de video, boton A: 1 = prender LED en la placa de consola, 0 = apagar
    HMI_REG_VIDEO_TECH_B        = 0x22, // Tecnologia de video, boton B: 1 = prender LED en la placa de consola, 0 = apagar
    HMI_REG_WIFI_ENABLE         = 0x23, // HMI -> Consola: prender/apagar wifi de la consola (1/0)
    HMI_REG_RL1                 = 0x24, // HMI -> Consola: 1=enciende RL1 (coil 0x0004 del robot), 0=apaga — se manda cuando el robot entra/sale de reversa
    HMI_REG_ROBOT_MODEL         = 0x25, // Consola -> HMI: modelo del robot conectado: 0=RD80, 1=RD90, 2=RD100
    HMI_REG_RL2                 = 0x26, // HMI -> Consola: 1=enciende RL2 (coil 0x0005 del robot), 0=apaga — se manda cuando el robot entra/sale de avance
    // BIDI: modo del boton del joystick (0=Centrar servo3, 1=LED (ciclo de
    // intensidad), 2=Centrar cabeza/cuello + cancelar giro automatico,
    // 3=Captura — sin accion propia todavia, solo dispara CAPTURE_EVENT). El
    // HMI manda el valor elegido y la consola confirma de vuelta con el
    // mismo registro (mismo patron que WIFI_STATUS: la UI espera la
    // confirmacion, no asume el valor que mando).
    HMI_REG_J1_BUTTON_MODE      = 0x27,
    HMI_REG_J2_BUTTON_MODE      = 0x28,
    HMI_REG_BLUETOOTH_MAC_HI    = 0x29, // Consola -> HMI: MAC BLE del dispositivo conectado, bits[15:0]=bytes 5-4
    HMI_REG_BLUETOOTH_MAC_LO    = 0x2A, // Consola -> HMI: MAC BLE del dispositivo conectado, bytes 3-0 (llega despues de MAC_HI)
    HMI_REG_BLUETOOTH_DISCONNECT = 0x2B, // HMI -> Consola: 1=desconecta el dispositivo BLE actual y vuelve a modo emparejamiento
    HMI_REG_BLUETOOTH_BLOCK      = 0x2C, // HMI -> Consola: 1=bloquea (lista negra, max 5 MACs) y desconecta el dispositivo BLE actual
    HMI_REG_BLUETOOTH_UNBLOCK_ALL = 0x2D, // HMI -> Consola: 1=borra toda la lista negra de MACs BLE bloqueadas
    // Consola -> HMI: el usuario presiono el boton del joystick estando en
    // modo Captura (HMI_REG_J1/J2_BUTTON_MODE == 3). Sin accion propia
    // definida todavia del lado del HMI.
    HMI_REG_J1_CAPTURE_EVENT    = 0x2E,
    HMI_REG_J2_CAPTURE_EVENT    = 0x2F,
    HMI_REG_IMU_ZERO            = 0x30, // HMI -> Consola: 1 = re-capturar la lectura actual del IMU como nuevo cero (ANG X/Y)
    HMI_REG_FW_BUILD_DATE       = 0x31, // Consola -> HMI: fecha de compilacion del FW consola: bits[31:16]=año, [15:8]=mes, [7:0]=dia (cada 2 s los primeros 10 s del boot)
    HMI_CMD_MAX
} hmi_reg_t;

/*Exponer funciones de main.c
  Para que otros archivos tengan acceso*/
void hmi_send_data(uint8_t reg, int32_t value);
void lcd_set_brightness(int brightness_percent);
void buzzer_nav_beep(void);
void buzzer_sound_3(void);
void hmi_deactivate_dynamic_nav(void);
void hmi_open_device_name_editor(void);
void hmi_open_wifi_editor(void);
void hmi_open_lock_pin_editor(void);
void hmi_set_lock_enabled(bool enabled);
bool hmi_get_lock_enabled(void);

typedef enum {
    LOG_OK   = 0,
    LOG_ERR  = 1,
    LOG_RX   = 2,
    LOG_TX   = 3,
    LOG_WARN = 4,
} log_type_t;

void hmi_log(log_type_t type, const char *msg);

// 0 = mostrar voltaje (V), 1 = mostrar porcentaje (%)
extern uint8_t g_bat_display_percent;

// 1 = alerta de bateria del robot habilitada (texto + parpadeo cuando esta
// critica, ver HMI_REG_ROBOT_VOLTAGE en main.c), 0 = deshabilitada (la
// barra/numero de bateria se siguen actualizando y coloreando normal, solo
// se suprime el texto de alerta y el parpadeo). Toggle en Settings>Battery.
extern uint8_t g_battery_alert_enabled;

// Actualiza el valor crudo de pulsos del encoder y refresca su label en
// GENERAL CONTROLS respetando el modo de visualizacion actual (pulsos/metros).
void hmi_encoder_set_raw(int32_t raw_pulses);

// Resetea la distancia mostrada a 0 y le avisa a la consola para que
// resetee su propio contador — usar esto en vez de hmi_encoder_set_raw(0)
// para cualquier boton/gesto de "reset" del encoder.
void hmi_encoder_reset(void);

// Refresca la barra de niveles (4 escalones) del panel de manejo segun el
// brillo actual (get_var_brightness()) — llamar despues de cualquier
// cambio de brillo del LED del robot, sea local (slider) o remoto
// (HMI_REG_ROBOT_LED_CHANGED).
void hmi_bigview_led_level_refresh(void);

// Demo de MODES (INICIAR/DETENER DEMO): secuencia suave de LED, cabeza y
// cuello que corre el propio HMI — ver main.c.
void hmi_demo_start(void);
void hmi_demo_stop(void);

// Callbacks de los widgets de Settings>Encoder y SystemInfo>Update — los
// widgets ahora se crean en ui/screens.c (junto con los demas submenus),
// pero la logica vive en main.c, asi que screens.c los referencia por nombre.
void enc_sb_increment_cb(lv_event_t *e);
void enc_sb_decrement_cb(lv_event_t *e);
void enc_preset_cb(lv_event_t *e);
void update_wifi_toggle_cb(lv_event_t *e);
void update_confirm_cb(lv_event_t *e);
void console_wifi_toggle_cb(lv_event_t *e);

// Carga la calibracion del encoder desde NVS en los spinboxes de
// Settings>Encoder. Debe llamarse despues de que esos spinboxes existan (ver
// create_panel_settings_encoder() en screens.c, y la construccion en etapas
// en app_main).
void enc_settings_load_from_nvs(void);

// ================================================================
// Preferencias de UI (tema/idioma/modo de bateria) — se guardan en NVS
// cuando el usuario las cambia desde Settings, y se cargan una vez al
// arrancar (ui_init, antes de aplicar tema/idioma) para que sobrevivan un
// reinicio en vez de volver siempre al default de fabrica.
// ================================================================
void hmi_ui_prefs_save_theme(int theme_idx);
void hmi_ui_prefs_save_lang(int lang_id);
void hmi_ui_prefs_save_bat_display(int percent);
void hmi_ui_prefs_save_battery_alert(int enabled);
int  hmi_ui_prefs_load_theme(void);       // default 1 (Classic)
int  hmi_ui_prefs_load_lang(void);        // default 0 (ES)
int  hmi_ui_prefs_load_bat_display(void); // default 0 (voltaje)
int  hmi_ui_prefs_load_battery_alert(void); // default 1 (habilitada)

// ================================================================
// Giro Automatico personalizado — "Control por Puntos" / "Config Auto
// Rotation" / Settings > Limites de Servo. Mismo patron que Encoder/Update:
// los widgets se crean en ui/screens.c pero toda la logica (estado en RAM,
// NVS, motor de reproduccion con interpolacion) vive en main.c.
// ================================================================

// Llamar una vez desde app_main, despues de create_panel_modes_auto_rotation()
// y create_panel_settings_srv_limits() — carga NVS a RAM y refresca las UI.
void hmi_auto_rotation_init(void);

// MODES — grilla principal
void modes_btn_control_por_puntos_cb(lv_event_t *e);
void modes_btn_config_auto_rotation_cb(lv_event_t *e);
void modes_btn_giro_automatico_cb(lv_event_t *e);    // Iniciar / Pausar (toggle)
void modes_btn_stop_giro_automatico_cb(lv_event_t *e); // Cancelar

// Control por Puntos — reutiliza los +/- de cabeza/cuello ORIGINALES
// (reubicados dentro de este panel en screens.c), con sus callbacks
// action_angle_*_btn_* de siempre; solo estos dos son nuevos.
void cp_btn_guardar_centrado_cb(lv_event_t *e);
void cp_btn_volver_cb(lv_event_t *e);

// Control Digital — joystick tactil de cabeza/cuello (MODES)
void modes_btn_control_digital_cb(lv_event_t *e);
void cd_btn_volver_cb(lv_event_t *e);
void cd_joystick_event_cb(lv_event_t *e);
void cd_btn_centrar_cb(lv_event_t *e);
void imu_zero_label_cb(lv_event_t *e); // tap en ANG X / ANG Y: re-nivelar IMU (HMI_REG_IMU_ZERO)
// Multitouch (GT911): todos los dedos en coordenadas de pantalla. En el
// simulador no hay multitouch (supported = false, 0 puntos).
bool hmi_touch_multi_supported(void);
uint8_t hmi_touch_get_points(lv_point_t *pts, uint8_t max);
void cd_motor_event_cb(lv_event_t *e);   // joystick del motor (HMI_REG_MOTOR)
void hmi_control_digital_motor_label_refresh(void); // "Motor: <estado>" (lo llama lang.c al cambiar de idioma)

// Config Auto Rotation — selector de recorrido
void autorot_btn_recorrido1_cb(lv_event_t *e);
void autorot_btn_recorrido2_cb(lv_event_t *e);
void autorot_picker_btn_volver_cb(lv_event_t *e);

// Config Auto Rotation — editor de puntos
void ar_angle_neck_dec_cb(lv_event_t *e);
void ar_angle_neck_inc_cb(lv_event_t *e);
void ar_angle_head_dec_cb(lv_event_t *e);
void ar_angle_head_inc_cb(lv_event_t *e);
void ar_btn_guardar_punto_cb(lv_event_t *e);
void ar_btn_eliminar_punto_cb(lv_event_t *e);
void ar_speed_dec_cb(lv_event_t *e);
void ar_speed_inc_cb(lv_event_t *e);
void ar_btn_probar_cb(lv_event_t *e);
void ar_btn_volver_cb(lv_event_t *e);
// user_data = indice de punto (0..RECORRIDO_MAX_POINTS-1), asignado por fila
// al reconstruir la lista en hmi_auto_rotation_editor_refresh_list().
void ar_point_row_clicked_cb(lv_event_t *e);

// Settings > Limites de Servo
// user_data empaquetado: servo_idx(0-2)*100 + (is_max?10:0) + (increase?1:0)
void sl_limit_btn_cb(lv_event_t *e);
void sl_btn_guardar_cb(lv_event_t *e);
// Refresca los 6 labels de Settings>Limites de Servo desde la copia en RAM
// (cargada al boot desde NVS). Llamar al entrar a ese panel.
void hmi_srv_limits_load_to_ui(void);

#endif