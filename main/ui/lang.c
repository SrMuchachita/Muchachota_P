#include <stdio.h>
#include "lang.h"
#include "screens.h"

void hmi_control_digital_motor_label_refresh(void); /* main.c (Control Digital) */

/* ---- Spanish ---- */
static const lang_strings_t s_es = {
    .tab_general        = "CONTROL GENERAL",
    .tab_modes          = "MODOS",
    .tab_settings       = "AJUSTES",
    .tab_sysinfo        = "SISTEMA",
    .sec_battery        = " BATERIA SISTEMA",
    .sec_tilt           = " INCLINACION",
    .sec_led_brightness = " BRILLO LED ROBOT",
    .sec_encoder        = " ENCODER",
    .lbl_robot_voltage  = "ROBOT",
    .lbl_console_voltage= "CONSOLA",
    .lbl_robot_percent  = "ROBOT",
    .lbl_console_percent= "CONSOLA",
    .lbl_angle_x        = "Angulo X",
    .lbl_angle_y        = "Angulo Y",
    .sec_neck           = " ANGULO CUELLO",
    .sec_head           = " ANGULO CABEZA",
    .btn_auto_rotation  = "INICIAR GIRO\nAUTOMATICO",
    .btn_start_demo     = "INICIAR DEMO",
    .btn_stop_demo      = "DETENER DEMO",
    .btn_reset          = "RESET",
    .btn_control_puntos       = "CONTROL POR\nPUNTOS",
    .btn_config_auto_rotation = "CONFIG AUTO\nROTATION",
    .btn_stop_auto_rotation   = "STOP GIRO\nAUTOMATICO",
    .btn_pausar_auto_rotation = "PAUSAR",
    .btn_reanudar_auto_rotation = "REANUDAR",
    .title_control_puntos     = " CONTROL POR PUNTOS",
    .btn_control_digital      = "CONTROL\nDIGITAL",
    .title_control_digital    = " CONTROL DIGITAL",
    .cd_lbl_head              = "Cabeza",
    .cd_lbl_neck              = "Cuello",
    .btn_centrar              = "Centrar",
    .cd_caption_motor         = "MOTOR",
    .cd_caption_servos        = "CABEZA / CUELLO",
    .cd_motor_dir             = { "DETENIDO", "ADELANTE", "ATRAS", "DERECHA", "IZQUIERDA" },
    .lbl_neck_servo2          = "Cuello (Servo 2):",
    .lbl_head_servo1          = "Cabeza (Servo 1):",
    .btn_guardar_centrado     = LV_SYMBOL_SAVE " Guardar centrado nuevo",
    .btn_volver               = LV_SYMBOL_LEFT " Volver",
    .title_config_auto_rotation = " CONFIG AUTO ROTATION",
    .sub_elegir_recorrido     = "Elegi el recorrido a editar:",
    .btn_recorrido1           = "Recorrido 1",
    .btn_recorrido2           = "Recorrido 2",
    .btn_guardar_punto        = LV_SYMBOL_SAVE " Guardar punto",
    .lbl_velocidad            = "VELOCIDAD",
    .btn_probar               = LV_SYMBOL_PLAY " Test",
    .btn_detener_prueba       = LV_SYMBOL_STOP " Detener",
    .nav_srv_limits           = "Limites Servo",
    .title_srv_limits         = " LIMITES DE SERVO",
    .desc_srv_limits          = "Rango de movimiento de cada servo (0-270 grados)",
    .lbl_minimo               = "Min.",
    .lbl_maximo               = "Max.",
    .btn_guardar_limites      = "Guardar limites",
    .nav_brightness     = "Brillo",
    .nav_theme          = "Tema",
    .nav_battery        = "Bateria",
    .nav_language       = "Idioma",
    .title_brightness   = " BRILLO",
    .title_appearance   = " APARIENCIA",
    .title_battery_display = " DISPLAY BATERIA",
    .title_language     = " IDIOMA",
    .lbl_screen         = "Pantalla :",
    .btn_dark           = "Modo Oscuro",
    .btn_classic        = "Clasico",
    .btn_light          = "Modo Claro",
    .btn_voltage        = "Voltaje (V)",
    .btn_percent        = "Porcentaje (%)",
    .nav_device         = "Dispositivo",
    .nav_version        = "Version",
    .nav_logs           = "Registros",
    .nav_guide          = "Guia",
    .title_device_info       = " INFO DISPOSITIVO",
    .title_version_info      = " INFO VERSION",
    .title_system_logs       = " REGISTROS",
    .title_quick_guide       = " GUIA RAPIDA",
    .guide_body              =
        "CONTROLES GENERALES:\n"
        "  Barra superior: estado online/Bluetooth y bateria de consola.\n"
        "  System Battery: nivel de bateria del robot.\n"
        "  Tilt: angulos de inclinacion X/Y en vivo.\n"
        "  Encoder: distancia recorrida - toca PIES/METROS para cambiar\n"
        "  de unidad, RESET para reiniciar el conteo.\n"
        "  Robot LED Brightness: control del LED del robot.\n\n"
        "MODOS:\n"
        "  Start/Stop Demo: inicia o detiene la secuencia demo.\n"
        "  Control por Puntos: mueve cabeza/cuello en vivo y guarda una\n"
        "  posicion central.\n"
        "  Config Auto Rotation: elegi Recorrido 1/2, guarda puntos de\n"
        "  cabeza/cuello, ajusta la velocidad (mantene presionado +/-\n"
        "  para repetir), Test para probarlo.\n"
        "  Iniciar Giro Automatico: reproduce el recorrido guardado;\n"
        "  Stop Giro Automatico lo cancela.\n\n"
        "AJUSTES:\n"
        "  Brillo, Tema (Dark/Classic/Light), tipo de bateria\n"
        "  (Voltios/%), Idioma (ES/EN/PT).\n"
        "  User: cambia el nombre del dispositivo y el PIN de bloqueo.\n"
        "  Encoder: calibra el perimetro del rodillo y pulsos/vuelta.\n"
        "  Servo Limits: minimo/maximo en grados para Servo 1/2/3.\n"
        "  Tecnologia: prende/apaga los LEDs de tecnologia de video\n"
        "  de la consola.\n\n"
        "INFO SISTEMA:\n"
        "  Device: numeros de serie y nombre del dispositivo.\n"
        "  Version: version de firmware/hardware/LVGL/ESP-IDF, fecha\n"
        "  de build, cantidad de arranques, firmware de la consola.\n"
        "  Logs: registro reciente del sistema.\n"
        "  Update: activa el WiFi de esta pantalla para buscar su\n"
        "  propia actualizacion. La seccion Console muestra el estado\n"
        "  de actualizacion de la consola y tambien deja activar su WiFi.\n"
        "  Guide: esta pantalla.",
    .alert_battery_critical  = "Bateria\ncritica",
    .alert_shutdown          = "APAGAR",
    .nav_user                = "Usuario",
    .title_user              = " USUARIO",
    .lbl_name                = "Nombre :",
    .btn_change_name         = "Cambiar Nombre",
    .btn_change_pin          = "Cambiar PIN",
    .lbl_enable_password     = "Habilitar contrasena",
    .title_device_name_editor= "NOMBRE DEL DISPOSITIVO",
    .btn_save                = "Guardar",
    .btn_cancel              = "Cancelar",
    .title_change_pin        = "CAMBIAR PIN",
    .title_dev_mode          = "MODO DESARROLLADOR",
    .sub_change_pin          = "Ingresa el nuevo PIN de 4 digitos",
    .sub_enter_pin           = "Ingresa el PIN para continuar",
    .title_new_lock_pin      = "NUEVO PIN DE BLOQUEO",
    .sub_lock_pin_digits     = "4 digitos",
    .lbl_lock_greeting_prefix= "%s",
    .lbl_lock_signing_in     = "Ingresando...",
    .lbl_lock_access_granted = "Acceso concedido",
    .lbl_lock_pin_incorrect  = "PIN incorrecto",
    .lbl_lock_tap_to_enter   = "Toca para ingresar",
    .nav_encoder             = "Encoder",
    .title_encoder           = " ENCODER",
    .desc_encoder            = "Perimetro del rodillo del encoder. Formula: Dist.(m) = Pulsos x Perimetro / 1000  |  Default: 85.20 mm",
    .lbl_perimeter           = "Perimetro:",
    .lbl_pulses_rev          = "Pulsos/vuelta:",
    .unit_pulses_rev         = "pulsos/vuelta",
    .fmt_encoder_footer      = "1 pulso = %.3f mm  \xC2\xB7  1 m = %.1f pulsos  \xC2\xB7  Formula: dist = pulsos x %.2f / (%ld x 1000)",
    .nav_technology          = "Tecnologia",
    .title_technology        = " TECNOLOGIA",
    .desc_technology         = "Tecnologia de video",
    .desc_tech_a             = "A: Cambio de senal de salida",
    .desc_tech_b             = "B: Resolucion de salida de senal o cambio de modo de TV",
    .nav_camera              = "Camara",
    .title_camera            = " CAMARA",
    .desc_camera             = "Indicador de reversa, segun la direccion del motor del robot",
    .cam_btn_front           = "Camara delantera",
    .cam_btn_rear            = "Camara trasera",
    .nav_bluetooth               = "Bluetooth",
    .title_bluetooth             = " BLUETOOTH",
    .desc_bluetooth              = "Dispositivo BLE conectado a la consola",
    .lbl_bluetooth_connected     = "Conectado",
    .lbl_bluetooth_disconnected  = "Sin conexion",
    .lbl_bluetooth_mac           = "MAC:",
    .lbl_bluetooth_password_caption = "Contrasena:",
    .btn_bluetooth_disconnect    = "Desconectar",
    .btn_bluetooth_block         = "Bloquear dispositivo",
    .btn_bluetooth_unblock_all   = "Borrar bloqueados",
    .title_wifi_editor       = "CONFIGURAR WIFI",
    .lbl_wifi_ssid           = "Red (SSID)",
    .lbl_wifi_pass           = "Contrasena",
    .btn_wifi_scan               = "Buscar redes",
    .btn_wifi_scan_manual        = "Escribir manualmente",
    .lbl_wifi_scanning           = "Buscando redes...",
    .lbl_wifi_scan_empty         = "No se encontraron redes",
    .lbl_wifi_scan_found_fmt     = "%d redes encontradas",
    .lbl_wifi_scan_busy          = "Escaneo no disponible, proba de nuevo",
    .nav_update              = "Actualizar",
    .title_update            = " ACTUALIZAR",
    .lbl_wifi_off            = "WiFi apagado",
    .lbl_connecting          = "Conectando...",
    .lbl_reconnecting        = "Reconectando...",
    .lbl_connected_prefix    = "Conectado: ",
    .btn_enable_wifi         = "Activar WiFi",
    .btn_disable_wifi        = "Desactivar WiFi",
    .lbl_updating            = "Actualizando...",
    .lbl_network_prefix      = "Red: ",
    .lbl_update_duration_note = "La actualizacion puede demorar aproximadamente 35 segundos",
    .ota_status_checking     = "Consultando servidor...",
    .ota_status_no_conn      = "Sin conexion al servidor",
    .ota_status_up_to_date   = "Firmware al dia",
    .ota_status_updating     = "Actualizando...",
    .ota_status_success      = "Actualizacion exitosa, reiniciando",
    .ota_status_failed       = "Fallo la actualizacion",
    .ota_status_unknown      = "Estado desconocido",
    .btn_feet                = "PIES",
    .btn_meters              = "METROS",
    .panel_drive_distance_caption = "DISTANCIA RECORRIDA",
    .panel_drive_trace_caption    = "TRAZA DE RECORRIDO",
    .panel_drive_robot_batt       = "ROBOT",
    .panel_drive_console_batt     = "CONSOLA",
};

/* ---- English ---- */
static const lang_strings_t s_en = {
    .tab_general        = "GENERAL CONTROLS",
    .tab_modes          = "MODES",
    .tab_settings       = "SETTINGS",
    .tab_sysinfo        = "SYSTEM INFO",
    .sec_battery        = " SYSTEM BATTERY",
    .sec_tilt           = " TILT",
    .sec_led_brightness = " ROBOT LED BRIGHTNESS",
    .sec_encoder        = " ENCODER",
    .lbl_robot_voltage  = "ROBOT",
    .lbl_console_voltage= "CONSOLE",
    .lbl_robot_percent  = "ROBOT",
    .lbl_console_percent= "CONSOLE",
    .lbl_angle_x        = "Angle X",
    .lbl_angle_y        = "Angle Y",
    .sec_neck           = " NECK START ANGLE",
    .sec_head           = " HEAD START ANGLE",
    .btn_auto_rotation  = "START AUTO\nROTATION",
    .btn_start_demo     = "START DEMO",
    .btn_stop_demo      = "STOP DEMO",
    .btn_reset          = "RESET",
    .btn_control_puntos       = "POINT\nCONTROL",
    .btn_config_auto_rotation = "CONFIG AUTO\nROTATION",
    .btn_stop_auto_rotation   = "STOP AUTO\nROTATION",
    .btn_pausar_auto_rotation = "PAUSE",
    .btn_reanudar_auto_rotation = "RESUME",
    .title_control_puntos     = " POINT CONTROL",
    .btn_control_digital      = "DIGITAL\nCONTROL",
    .title_control_digital    = " DIGITAL CONTROL",
    .cd_lbl_head              = "Head",
    .cd_lbl_neck              = "Neck",
    .btn_centrar              = "Center",
    .cd_caption_motor         = "MOTOR",
    .cd_caption_servos        = "HEAD / NECK",
    .cd_motor_dir             = { "STOPPED", "FORWARD", "REVERSE", "RIGHT", "LEFT" },
    .lbl_neck_servo2          = "Neck (Servo 2):",
    .lbl_head_servo1          = "Head (Servo 1):",
    .btn_guardar_centrado     = LV_SYMBOL_SAVE " Save new center",
    .btn_volver               = LV_SYMBOL_LEFT " Back",
    .title_config_auto_rotation = " CONFIG AUTO ROTATION",
    .sub_elegir_recorrido     = "Choose the route to edit:",
    .btn_recorrido1           = "Route 1",
    .btn_recorrido2           = "Route 2",
    .btn_guardar_punto        = LV_SYMBOL_SAVE " Save point",
    .lbl_velocidad            = "SPEED",
    .btn_probar               = LV_SYMBOL_PLAY " Test",
    .btn_detener_prueba       = LV_SYMBOL_STOP " Stop",
    .nav_srv_limits           = "Servo Limits",
    .title_srv_limits         = " SERVO LIMITS",
    .desc_srv_limits          = "Range of motion for each servo (0-270 degrees)",
    .lbl_minimo               = "Min.",
    .lbl_maximo               = "Max.",
    .btn_guardar_limites      = "Save limits",
    .nav_brightness     = "Brightness",
    .nav_theme          = "Theme",
    .nav_battery        = "Battery",
    .nav_language       = "Language",
    .title_brightness   = " BRIGHTNESS",
    .title_appearance   = " APPEARANCE",
    .title_battery_display = " BATTERY DISPLAY",
    .title_language     = " LANGUAGE",
    .lbl_screen         = "Screen :",
    .btn_dark           = "Dark Mode",
    .btn_classic        = "Classic",
    .btn_light          = "Light Mode",
    .btn_voltage        = "Voltage (V)",
    .btn_percent        = "Percent (%)",
    .nav_device         = "Device",
    .nav_version        = "Version",
    .nav_logs           = "Logs",
    .nav_guide          = "Guide",
    .title_device_info       = " DEVICE INFORMATION",
    .title_version_info      = " VERSION INFO",
    .title_system_logs       = " SYSTEM LOGS",
    .title_quick_guide       = " QUICK GUIDE",
    .guide_body              =
        "GENERAL CONTROLS:\n"
        "  Top bar: online/Bluetooth status and console battery.\n"
        "  System Battery: robot battery level.\n"
        "  Tilt: live X/Y inclination angles.\n"
        "  Encoder: distance traveled - tap FT/METERS to switch units,\n"
        "  RESET to zero it.\n"
        "  Robot LED Brightness: slider for the robot's onboard LED.\n\n"
        "MODES:\n"
        "  Start/Stop Demo: run or stop the preset demo sequence.\n"
        "  Control por Puntos: jog head/neck live and save a center\n"
        "  position.\n"
        "  Config Auto Rotation: pick Recorrido 1/2, save head/neck\n"
        "  points, set speed (hold +/- to repeat fast), Test to preview.\n"
        "  Iniciar Giro Automatico: play the saved recorrido; Stop Giro\n"
        "  Automatico cancels it.\n\n"
        "SETTINGS:\n"
        "  Brightness, Theme (Dark/Classic/Light), Battery display\n"
        "  (Volts/%), Language (ES/EN/PT).\n"
        "  User: set the device name and a lock PIN for the screen.\n"
        "  Encoder: calibrate roller perimeter and pulses/rev.\n"
        "  Servo Limits: min/max degrees for Servo 1/2/3.\n"
        "  Tecnologia: toggle the console's video tech LEDs.\n\n"
        "SYSTEM INFO:\n"
        "  Device: serial numbers and device name.\n"
        "  Version: firmware/hardware/LVGL/ESP-IDF versions, build date,\n"
        "  boot count, console firmware.\n"
        "  Logs: recent system log.\n"
        "  Update: turn on this screen's WiFi to check for its own\n"
        "  firmware update. The Console section shows the console\n"
        "  board's own update status and lets you turn on its WiFi too.\n"
        "  Guide: this screen.",
    .alert_battery_critical  = "Battery\ncritical",
    .alert_shutdown          = "SHUTDOWN",
    .nav_user                = "User",
    .title_user              = " USER",
    .lbl_name                = "Name :",
    .btn_change_name         = "Change Name",
    .btn_change_pin          = "Change PIN",
    .lbl_enable_password     = "Enable password",
    .title_device_name_editor= "DEVICE NAME",
    .btn_save                = "Save",
    .btn_cancel              = "Cancel",
    .title_change_pin        = "CHANGE PIN",
    .title_dev_mode          = "DEVELOPER MODE",
    .sub_change_pin          = "Enter the new 4-digit PIN",
    .sub_enter_pin           = "Enter the PIN to continue",
    .title_new_lock_pin      = "NEW LOCK PIN",
    .sub_lock_pin_digits     = "4 digits",
    .lbl_lock_greeting_prefix= "%s",
    .lbl_lock_signing_in     = "Signing in...",
    .lbl_lock_access_granted = "Access granted",
    .lbl_lock_pin_incorrect  = "Incorrect PIN",
    .lbl_lock_tap_to_enter   = "Tap to enter",
    .nav_encoder             = "Encoder",
    .title_encoder           = " ENCODER",
    .desc_encoder            = "Encoder roller perimeter. Formula: Dist.(m) = Pulses x Perimeter / 1000  |  Default: 85.20 mm",
    .lbl_perimeter           = "Perimeter:",
    .lbl_pulses_rev          = "Pulses/rev:",
    .unit_pulses_rev         = "pulses/rev",
    .fmt_encoder_footer      = "1 pulse = %.3f mm  \xC2\xB7  1 m = %.1f pulses  \xC2\xB7  Formula: dist = pulses x %.2f / (%ld x 1000)",
    .nav_technology          = "Technology",
    .title_technology        = " TECHNOLOGY",
    .desc_technology         = "Video technology",
    .desc_tech_a             = "A: Output signal change",
    .desc_tech_b             = "B: Output signal resolution or TV mode change",
    .nav_camera              = "Camera",
    .title_camera            = " CAMERA",
    .desc_camera             = "Reverse indicator, driven by the robot's motor direction",
    .cam_btn_front           = "Front camera",
    .cam_btn_rear            = "Rear camera",
    .nav_bluetooth               = "Bluetooth",
    .title_bluetooth             = " BLUETOOTH",
    .desc_bluetooth              = "BLE device connected to the console",
    .lbl_bluetooth_connected     = "Connected",
    .lbl_bluetooth_disconnected  = "No connection",
    .lbl_bluetooth_mac           = "MAC:",
    .lbl_bluetooth_password_caption = "Password:",
    .btn_bluetooth_disconnect    = "Disconnect",
    .btn_bluetooth_block         = "Block device",
    .btn_bluetooth_unblock_all   = "Clear blocklist",
    .title_wifi_editor       = "WIFI SETUP",
    .lbl_wifi_ssid           = "Network (SSID)",
    .lbl_wifi_pass           = "Password",
    .btn_wifi_scan               = "Scan networks",
    .btn_wifi_scan_manual        = "Enter manually",
    .lbl_wifi_scanning           = "Scanning for networks...",
    .lbl_wifi_scan_empty         = "No networks found",
    .lbl_wifi_scan_found_fmt     = "%d networks found",
    .lbl_wifi_scan_busy          = "Scan unavailable, try again",
    .nav_update              = "Update",
    .title_update            = " UPDATE",
    .lbl_wifi_off            = "WiFi off",
    .lbl_connecting          = "Connecting...",
    .lbl_reconnecting        = "Reconnecting...",
    .lbl_connected_prefix    = "Connected: ",
    .btn_enable_wifi         = "Enable WiFi",
    .btn_disable_wifi        = "Disable WiFi",
    .lbl_updating            = "Updating...",
    .lbl_network_prefix      = "Network: ",
    .lbl_update_duration_note = "The update may take approximately 35 seconds",
    .ota_status_checking     = "Checking server...",
    .ota_status_no_conn      = "No connection to server",
    .ota_status_up_to_date   = "Firmware up to date",
    .ota_status_updating     = "Updating...",
    .ota_status_success      = "Update successful, restarting",
    .ota_status_failed       = "Update failed",
    .ota_status_unknown      = "Unknown status",
    .btn_feet                = "FEET",
    .btn_meters              = "METERS",
    .panel_drive_distance_caption = "DISTANCE TRAVELED",
    .panel_drive_trace_caption    = "TRAVEL TRACE",
    .panel_drive_robot_batt       = "ROBOT",
    .panel_drive_console_batt     = "CONSOLE",
};

/* ---- Portuguese ---- */
static const lang_strings_t s_pt = {
    .tab_general        = "CONTROLES GERAIS",
    .tab_modes          = "MODOS",
    .tab_settings       = "CONFIGURACOES",
    .tab_sysinfo        = "INFO SISTEMA",
    .sec_battery        = " BATERIA SISTEMA",
    .sec_tilt           = " INCLINACAO",
    .sec_led_brightness = " BRILHO LED ROBO",
    .sec_encoder        = " ENCODER",
    .lbl_robot_voltage  = "ROBO",
    .lbl_console_voltage= "CONSOLE",
    .lbl_robot_percent  = "ROBO",
    .lbl_console_percent= "CONSOLE",
    .lbl_angle_x        = "Angulo X",
    .lbl_angle_y        = "Angulo Y",
    .sec_neck           = " ANGULO PESCOCO",
    .sec_head           = " ANGULO CABECA",
    .btn_auto_rotation  = "INICIAR ROTACAO\nAUTOMATICA",
    .btn_start_demo     = "INICIAR DEMO",
    .btn_stop_demo      = "PARAR DEMO",
    .btn_reset          = "RESET",
    .btn_control_puntos       = "CONTROLE POR\nPONTOS",
    .btn_config_auto_rotation = "CONFIG ROTACAO\nAUTOMATICA",
    .btn_stop_auto_rotation   = "PARAR ROTACAO\nAUTOMATICA",
    .btn_pausar_auto_rotation = "PAUSAR",
    .btn_reanudar_auto_rotation = "RETOMAR",
    .title_control_puntos     = " CONTROLE POR PONTOS",
    .btn_control_digital      = "CONTROLE\nDIGITAL",
    .title_control_digital    = " CONTROLE DIGITAL",
    .cd_lbl_head              = "Cabeca",
    .cd_lbl_neck              = "Pescoco",
    .btn_centrar              = "Centralizar",
    .cd_caption_motor         = "MOTOR",
    .cd_caption_servos        = "CABECA / PESCOCO",
    .cd_motor_dir             = { "PARADO", "FRENTE", "RE", "DIREITA", "ESQUERDA" },
    .lbl_neck_servo2          = "Pescoco (Servo 2):",
    .lbl_head_servo1          = "Cabeca (Servo 1):",
    .btn_guardar_centrado     = LV_SYMBOL_SAVE " Salvar novo centro",
    .btn_volver               = LV_SYMBOL_LEFT " Voltar",
    .title_config_auto_rotation = " CONFIG ROTACAO AUTOMATICA",
    .sub_elegir_recorrido     = "Escolha o percurso a editar:",
    .btn_recorrido1           = "Percurso 1",
    .btn_recorrido2           = "Percurso 2",
    .btn_guardar_punto        = LV_SYMBOL_SAVE " Salvar ponto",
    .lbl_velocidad            = "VELOCIDADE",
    .btn_probar               = LV_SYMBOL_PLAY " Testar",
    .btn_detener_prueba       = LV_SYMBOL_STOP " Parar",
    .nav_srv_limits           = "Limites Servo",
    .title_srv_limits         = " LIMITES DE SERVO",
    .desc_srv_limits          = "Faixa de movimento de cada servo (0-270 graus)",
    .lbl_minimo               = "Min.",
    .lbl_maximo               = "Max.",
    .btn_guardar_limites      = "Salvar limites",
    .nav_brightness     = "Brilho",
    .nav_theme          = "Tema",
    .nav_battery        = "Bateria",
    .nav_language       = "Idioma",
    .title_brightness   = " BRILHO",
    .title_appearance   = " APARENCIA",
    .title_battery_display = " DISPLAY BATERIA",
    .title_language     = " IDIOMA",
    .lbl_screen         = "Tela :",
    .btn_dark           = "Modo Escuro",
    .btn_classic        = "Classico",
    .btn_light          = "Modo Claro",
    .btn_voltage        = "Tensao (V)",
    .btn_percent        = "Porcentagem (%)",
    .nav_device         = "Dispositivo",
    .nav_version        = "Versao",
    .nav_logs           = "Registros",
    .nav_guide          = "Guia",
    .title_device_info       = " INFO DISPOSITIVO",
    .title_version_info      = " INFO VERSAO",
    .title_system_logs       = " LOGS SISTEMA",
    .title_quick_guide       = " GUIA RAPIDA",
    .guide_body              =
        "CONTROLES GERAIS:\n"
        "  Barra superior: status online/Bluetooth e bateria do console.\n"
        "  System Battery: nivel de bateria do robo.\n"
        "  Tilt: angulos de inclinacao X/Y em tempo real.\n"
        "  Encoder: distancia percorrida - toque PES/METROS para trocar\n"
        "  a unidade, RESET para zerar a contagem.\n"
        "  Robot LED Brightness: controle do LED do robo.\n\n"
        "MODOS:\n"
        "  Start/Stop Demo: inicia ou para a sequencia demo.\n"
        "  Control por Puntos: mova cabeca/pescoco ao vivo e salve uma\n"
        "  posicao central.\n"
        "  Config Auto Rotation: escolha Recorrido 1/2, salve pontos de\n"
        "  cabeca/pescoco, ajuste a velocidade (segure +/- para\n"
        "  repetir), Test para testar.\n"
        "  Iniciar Giro Automatico: reproduz o percurso salvo; Stop Giro\n"
        "  Automatico cancela.\n\n"
        "CONFIGURACOES:\n"
        "  Brilho, Tema (Dark/Classic/Light), tipo de bateria\n"
        "  (Volts/%), Idioma (ES/EN/PT).\n"
        "  User: altera o nome do dispositivo e o PIN de bloqueio.\n"
        "  Encoder: calibra o perimetro do rolete e pulsos/volta.\n"
        "  Servo Limits: minimo/maximo em graus para Servo 1/2/3.\n"
        "  Tecnologia: liga/desliga os LEDs de tecnologia de video\n"
        "  do console.\n\n"
        "INFO SISTEMA:\n"
        "  Device: numeros de serie e nome do dispositivo.\n"
        "  Version: versao de firmware/hardware/LVGL/ESP-IDF, data do\n"
        "  build, numero de inicializacoes, firmware do console.\n"
        "  Logs: log recente do sistema.\n"
        "  Update: ative o WiFi desta tela para buscar sua propria\n"
        "  atualizacao. A secao Console mostra o status de atualizacao\n"
        "  do console e tambem permite ativar o WiFi dele.\n"
        "  Guide: esta tela.",
    .alert_battery_critical  = "Bateria\ncritica",
    .alert_shutdown          = "DESLIGAR",
    .nav_user                = "Usuario",
    .title_user              = " USUARIO",
    .lbl_name                = "Nome :",
    .btn_change_name         = "Alterar Nome",
    .btn_change_pin          = "Alterar PIN",
    .lbl_enable_password     = "Habilitar senha",
    .title_device_name_editor= "NOME DO DISPOSITIVO",
    .btn_save                = "Salvar",
    .btn_cancel              = "Cancelar",
    .title_change_pin        = "ALTERAR PIN",
    .title_dev_mode          = "MODO DESENVOLVEDOR",
    .sub_change_pin          = "Digite o novo PIN de 4 digitos",
    .sub_enter_pin           = "Digite o PIN para continuar",
    .title_new_lock_pin      = "NOVO PIN DE BLOQUEIO",
    .sub_lock_pin_digits     = "4 digitos",
    .lbl_lock_greeting_prefix= "%s",
    .lbl_lock_signing_in     = "Entrando...",
    .lbl_lock_access_granted = "Acesso concedido",
    .lbl_lock_pin_incorrect  = "PIN incorreto",
    .lbl_lock_tap_to_enter   = "Toque para entrar",
    .nav_encoder             = "Encoder",
    .title_encoder           = " ENCODER",
    .desc_encoder            = "Perimetro do rolete do encoder. Formula: Dist.(m) = Pulsos x Perimetro / 1000  |  Padrao: 85.20 mm",
    .lbl_perimeter           = "Perimetro:",
    .lbl_pulses_rev          = "Pulsos/volta:",
    .unit_pulses_rev         = "pulsos/volta",
    .fmt_encoder_footer      = "1 pulso = %.3f mm  \xC2\xB7  1 m = %.1f pulsos  \xC2\xB7  Formula: dist = pulsos x %.2f / (%ld x 1000)",
    .nav_technology          = "Tecnologia",
    .title_technology        = " TECNOLOGIA",
    .desc_technology         = "Tecnologia de video",
    .desc_tech_a             = "A: Mudanca de sinal de saida",
    .desc_tech_b             = "B: Resolucao de saida de sinal ou mudanca de modo de TV",
    .nav_camera              = "Camera",
    .title_camera            = " CAMERA",
    .desc_camera             = "Indicador de re, controlado pela direcao do motor do robo",
    .cam_btn_front           = "Camera frontal",
    .cam_btn_rear            = "Camera traseira",
    .nav_bluetooth               = "Bluetooth",
    .title_bluetooth             = " BLUETOOTH",
    .desc_bluetooth              = "Dispositivo BLE conectado ao console",
    .lbl_bluetooth_connected     = "Conectado",
    .lbl_bluetooth_disconnected  = "Sem conexao",
    .lbl_bluetooth_mac           = "MAC:",
    .lbl_bluetooth_password_caption = "Senha:",
    .btn_bluetooth_disconnect    = "Desconectar",
    .btn_bluetooth_block         = "Bloquear dispositivo",
    .btn_bluetooth_unblock_all   = "Limpar bloqueados",
    .title_wifi_editor       = "CONFIGURAR WIFI",
    .lbl_wifi_ssid           = "Rede (SSID)",
    .lbl_wifi_pass           = "Senha",
    .btn_wifi_scan               = "Buscar redes",
    .btn_wifi_scan_manual        = "Escrever manualmente",
    .lbl_wifi_scanning           = "Buscando redes...",
    .lbl_wifi_scan_empty         = "Nenhuma rede encontrada",
    .lbl_wifi_scan_found_fmt     = "%d redes encontradas",
    .lbl_wifi_scan_busy          = "Escaneamento indisponivel, tente de novo",
    .nav_update              = "Atualizar",
    .title_update            = " ATUALIZAR",
    .lbl_wifi_off            = "WiFi desligado",
    .lbl_connecting          = "Conectando...",
    .lbl_reconnecting        = "Reconectando...",
    .lbl_connected_prefix    = "Conectado: ",
    .btn_enable_wifi         = "Ativar WiFi",
    .btn_disable_wifi        = "Desativar WiFi",
    .lbl_updating            = "Atualizando...",
    .lbl_network_prefix      = "Rede: ",
    .lbl_update_duration_note = "A atualizacao pode demorar aproximadamente 35 segundos",
    .ota_status_checking     = "Consultando servidor...",
    .ota_status_no_conn      = "Sem conexao com o servidor",
    .ota_status_up_to_date   = "Firmware atualizado",
    .ota_status_updating     = "Atualizando...",
    .ota_status_success      = "Atualizacao concluida, reiniciando",
    .ota_status_failed       = "Falha na atualizacao",
    .ota_status_unknown      = "Status desconhecido",
    .btn_feet                = "PES",
    .btn_meters              = "METROS",
    .panel_drive_distance_caption = "DISTANCIA PERCORRIDA",
    .panel_drive_trace_caption    = "TRACO DO PERCURSO",
    .panel_drive_robot_batt       = "ROBO",
    .panel_drive_console_batt     = "CONSOLE",
};

/* ---- Runtime state ---- */
static const lang_strings_t *s_table[LANG_COUNT] = { &s_es, &s_en, &s_pt };
static lang_id_t             s_id  = LANG_EN;
const  lang_strings_t       *g_lang = &s_en;

void lang_set(lang_id_t id) {
    if ((unsigned)id >= LANG_COUNT) id = LANG_EN;
    s_id   = id;
    g_lang = s_table[id];
}

lang_id_t lang_get(void) { return s_id; }

/* ---- Apply current language to all UI labels ---- */
#define LBL(obj, txt)      lv_label_set_text((obj), (txt))
#define CLBL(obj, txt)     lv_label_set_text(lv_obj_get_child((obj), 0), (txt))

void lang_apply(void) {
    const lang_strings_t *L = g_lang;
    if (!L) return;

    /* Tab bar */
    lv_obj_t *tab_bar = lv_tabview_get_tab_bar(objects.tabview);
    const char *tabs[4] = { L->tab_general, L->tab_modes, L->tab_settings, L->tab_sysinfo };
    uint32_t n = lv_obj_get_child_count(tab_bar);
    for (uint32_t i = 0; i < n && i < 4; i++) {
        lv_obj_t *lbl = lv_obj_get_child(lv_obj_get_child(tab_bar, i), 0);
        if (lbl) lv_label_set_text(lbl, tabs[i]);
    }

    /* General Controls - section titles (labels with left border) */
    LBL(objects.obj7,  L->sec_battery);
    LBL(objects.obj11, L->sec_tilt);
    LBL(objects.obj15, L->sec_led_brightness);
    LBL(objects.obj18, L->sec_encoder);

    /* General Controls - field labels */
    LBL(objects.robot_voltage_caption,   L->lbl_robot_voltage);
    LBL(objects.console_voltage_caption, L->lbl_console_voltage);
    LBL(objects.obj12, L->lbl_angle_x);
    LBL(objects.obj13, L->lbl_angle_y);

    /* Modes - section titles */
    LBL(objects.obj20, L->sec_neck);
    LBL(objects.obj22, L->sec_head);

    /* Modes - grilla 2x3 (obj23/24/25 son los labels directos de giro
     * automatico/start demo/stop demo; el texto de giro automatico durante
     * Pausar/Reanudar lo pisa hmi_extra_panels_apply_lang() en main.c segun
     * el estado de reproduccion). */
    LBL(objects.obj23, L->btn_auto_rotation);
    LBL(objects.obj24, L->btn_start_demo);
    LBL(objects.obj25, L->btn_stop_demo);
    CLBL(objects.btn_control_por_puntos,      L->btn_control_puntos);
    CLBL(objects.btn_config_auto_rotation,    L->btn_config_auto_rotation);
    CLBL(objects.btn_stop_giro_automatico,    L->btn_stop_auto_rotation);
    CLBL(objects.btn_control_digital,         L->btn_control_digital);
    CLBL(objects.btn_encoder_reset, L->btn_reset);

    /* Modes - Control por Puntos (pantalla completa, barra superior fija).
     * Los paneles cuello/cabeza que contiene son objects.obj19/obj21
     * reubicados — sus titulos (obj20/obj22) ya se traducen arriba via
     * L->sec_neck/L->sec_head. */
    LBL(objects.cp_title_label, L->title_control_puntos);
    CLBL(objects.cp_btn_guardar_centrado, L->btn_guardar_centrado);
    CLBL(objects.cp_btn_volver,           L->btn_volver);

    /* Modes - Control Digital (joystick tactil cabeza/cuello) */
    LBL(objects.cd_title_label, L->title_control_digital);
    CLBL(objects.cd_btn_volver, L->btn_volver);
    CLBL(objects.cd_btn_centrar, L->btn_centrar);
    LBL(objects.cd_motor_caption, L->cd_caption_motor);
    LBL(objects.cd_servo_caption, L->cd_caption_servos);
    hmi_control_digital_motor_label_refresh(); /* "Motor: <estado>" en el idioma nuevo */

    /* Modes - Config Auto Rotation: selector de recorrido */
    LBL(objects.autorot_picker_title_label,    L->title_config_auto_rotation);
    LBL(objects.autorot_picker_subtitle_label, L->sub_elegir_recorrido);
    CLBL(objects.autorot_btn_recorrido1,      L->btn_recorrido1);
    CLBL(objects.autorot_btn_recorrido2,      L->btn_recorrido2);
    CLBL(objects.autorot_picker_btn_volver,   L->btn_volver);

    /* Modes - Config Auto Rotation: editor de puntos (el titulo dinamico
     * "Recorrido N" lo mantiene main.c al entrar/cambiar de recorrido; los
     * captions "neck (servo 2)"/"head (servo 1)" y las etiquetas de
     * telemetria quedan en ingles tecnico a proposito, como en el mockup). */
    LBL(objects.ar_speed_caption_label, L->lbl_velocidad);
    CLBL(objects.ar_btn_guardar_punto, L->btn_guardar_punto);
    CLBL(objects.ar_btn_probar,        L->btn_probar);
    CLBL(objects.ar_btn_volver,        L->btn_volver);

    /* Settings - Servo Limits nav + panel (0=title,1=desc,2=encabezado,
     * 3=fila minimo,4=fila maximo,5=guardar) */
    CLBL(objects.settings_btn_srv_limits, L->nav_srv_limits);
    if (objects.settings_content_srv_limits) {
        lv_obj_t *panel = objects.settings_content_srv_limits;
        lv_obj_t *title = lv_obj_get_child(panel, 0);
        if (title) lv_label_set_text(title, L->title_srv_limits);
        lv_obj_t *desc = lv_obj_get_child(panel, 1);
        if (desc) lv_label_set_text(desc, L->desc_srv_limits);
        lv_obj_t *min_row = lv_obj_get_child(panel, 3);
        if (min_row) { lv_obj_t *key = lv_obj_get_child(min_row, 0); if (key) lv_label_set_text(key, L->lbl_minimo); }
        lv_obj_t *max_row = lv_obj_get_child(panel, 4);
        if (max_row) { lv_obj_t *key = lv_obj_get_child(max_row, 0); if (key) lv_label_set_text(key, L->lbl_maximo); }
    }
    CLBL(objects.sl_btn_guardar, L->btn_guardar_limites);

    /* Settings - nav buttons */
    CLBL(objects.settings_btn_brightness, L->nav_brightness);
    CLBL(objects.settings_btn_theme,      L->nav_theme);
    CLBL(objects.settings_btn_battery,    L->nav_battery);
    CLBL(objects.settings_btn_language,   L->nav_language);

    /* Settings - content panel titles (child 0 of each panel) */
    CLBL(objects.settings_content_brightness, L->title_brightness);
    CLBL(objects.settings_content_theme,      L->title_appearance);
    CLBL(objects.settings_content_battery,    L->title_battery_display);
    CLBL(objects.settings_content_language,   L->title_language);

    /* Settings - Brightness: "Screen :" label is child 0 of obj28 (slider row) */
    CLBL(objects.obj28, L->lbl_screen);

    /* Settings - Theme buttons */
    CLBL(objects.settings_btn_theme_dark,    L->btn_dark);
    CLBL(objects.settings_btn_theme_classic, L->btn_classic);
    CLBL(objects.settings_btn_theme_light,   L->btn_light);

    /* Settings - Battery buttons */
    CLBL(objects.settings_btn_bat_voltage, L->btn_voltage);
    CLBL(objects.settings_btn_bat_percent, L->btn_percent);

    /* Sysinfo - nav buttons */
    CLBL(objects.sysinfo_btn_device,  L->nav_device);
    CLBL(objects.sysinfo_btn_version, L->nav_version);
    CLBL(objects.sysinfo_btn_guide,   L->nav_guide);

    /* Sysinfo - content panel titles (child 0 of each panel) */
    CLBL(objects.sysinfo_content_device,  L->title_device_info);
    CLBL(objects.sysinfo_content_version, L->title_version_info);
    CLBL(objects.sysinfo_content_guide,   L->title_quick_guide);

    /* Sysinfo - guide body text (child 1 of guide panel) */
    {
        lv_obj_t *guide_body = lv_obj_get_child(objects.sysinfo_content_guide, 1);
        if (guide_body) lv_label_set_text(guide_body, L->guide_body);
    }

    /* Settings - User nav button */
    CLBL(objects.settings_btn_user, L->nav_user);

    /* Settings - User panel (child order: 0=title, 1=name row, 2=buttons row, 3=password row) */
    if (objects.settings_content_user) {
        lv_obj_t *panel = objects.settings_content_user;
        lv_obj_t *title = lv_obj_get_child(panel, 0);
        if (title) lv_label_set_text(title, L->title_user);

        lv_obj_t *name_row = lv_obj_get_child(panel, 1);
        if (name_row) {
            lv_obj_t *name_lbl = lv_obj_get_child(name_row, 0);
            if (name_lbl) lv_label_set_text(name_lbl, L->lbl_name);
        }

        lv_obj_t *btn_row = lv_obj_get_child(panel, 2);
        if (btn_row) {
            lv_obj_t *btn_name = lv_obj_get_child(btn_row, 0);
            if (btn_name) CLBL(btn_name, L->btn_change_name);
            lv_obj_t *btn_pin = lv_obj_get_child(btn_row, 1);
            if (btn_pin) CLBL(btn_pin, L->btn_change_pin);
        }

        lv_obj_t *pw_row = lv_obj_get_child(panel, 3);
        if (pw_row) {
            lv_obj_t *pw_lbl = lv_obj_get_child(pw_row, 0);
            if (pw_lbl) lv_label_set_text(pw_lbl, L->lbl_enable_password);
        }
    }

    /* Settings - Encoder nav button */
    CLBL(objects.settings_btn_encoder, L->nav_encoder);

    /* Settings - Encoder panel (child order: 0=title,1=desc,2=perimeter row,
     * 3=presets,4=pulses/rev row,5=footer). El footer se recalcula del lado
     * de main.c (formula con numeros), no aca. */
    if (objects.settings_content_encoder) {
        lv_obj_t *panel = objects.settings_content_encoder;
        lv_obj_t *title = lv_obj_get_child(panel, 0);
        if (title) lv_label_set_text(title, L->title_encoder);
        lv_obj_t *desc = lv_obj_get_child(panel, 1);
        if (desc) lv_label_set_text(desc, L->desc_encoder);
        lv_obj_t *perim_row = lv_obj_get_child(panel, 2);
        if (perim_row) {
            lv_obj_t *key = lv_obj_get_child(perim_row, 0);
            if (key) lv_label_set_text(key, L->lbl_perimeter);
        }
        lv_obj_t *ppr_row = lv_obj_get_child(panel, 4);
        if (ppr_row) {
            lv_obj_t *key = lv_obj_get_child(ppr_row, 0);
            if (key) lv_label_set_text(key, L->lbl_pulses_rev);
            lv_obj_t *unit = lv_obj_get_child(ppr_row, 2);
            if (unit) lv_label_set_text(unit, L->unit_pulses_rev);
        }
    }

    /* Settings - Technology nav button + panel (0=title, 1=desc, 2=fila
     * botones A/B, 3=desc A, 4=desc B) */
    CLBL(objects.settings_btn_tecnologia, L->nav_technology);
    if (objects.settings_content_tecnologia) {
        lv_obj_t *panel = objects.settings_content_tecnologia;
        lv_obj_t *title = lv_obj_get_child(panel, 0);
        if (title) lv_label_set_text(title, L->title_technology);
        lv_obj_t *desc = lv_obj_get_child(panel, 1);
        if (desc) lv_label_set_text(desc, L->desc_technology);
    }
    if (objects.tech_desc_a) lv_label_set_text(objects.tech_desc_a, L->desc_tech_a);
    if (objects.tech_desc_b) lv_label_set_text(objects.tech_desc_b, L->desc_tech_b);

    /* Settings - Camera nav button + panel (0=titulo, 1=descripcion,
     * 2=fila LED + ON/OFF) */
    CLBL(objects.settings_btn_camera, L->nav_camera);
    if (objects.settings_content_camera) {
        lv_obj_t *panel = objects.settings_content_camera;
        lv_obj_t *title = lv_obj_get_child(panel, 0);
        if (title) lv_label_set_text(title, L->title_camera);
        lv_obj_t *desc = lv_obj_get_child(panel, 1);
        if (desc) lv_label_set_text(desc, L->desc_camera);
    }
    if (objects.cam_rl1_btn_off) CLBL(objects.cam_rl1_btn_off, L->cam_btn_front);
    if (objects.cam_rl1_btn_on)  CLBL(objects.cam_rl1_btn_on,  L->cam_btn_rear);

    /* Settings - Bluetooth nav button + panel (0=titulo, 1=desc; el label
     * de estado Conectado/Sin conexion depende del estado actual — ver
     * hmi_extra_panels_apply_lang()) */
    CLBL(objects.settings_btn_bluetooth, L->nav_bluetooth);
    if (objects.settings_content_bluetooth) {
        lv_obj_t *panel = objects.settings_content_bluetooth;
        lv_obj_t *title = lv_obj_get_child(panel, 0);
        if (title) lv_label_set_text(title, L->title_bluetooth);
        lv_obj_t *desc = lv_obj_get_child(panel, 1);
        if (desc) lv_label_set_text(desc, L->desc_bluetooth);
    }
    if (objects.bt_panel_mac_caption) lv_label_set_text(objects.bt_panel_mac_caption, L->lbl_bluetooth_mac);
    if (objects.bt_panel_password_caption) lv_label_set_text(objects.bt_panel_password_caption, L->lbl_bluetooth_password_caption);
    CLBL(objects.bt_panel_disconnect_btn, L->btn_bluetooth_disconnect);
    CLBL(objects.bt_panel_block_btn, L->btn_bluetooth_block);
    CLBL(objects.bt_panel_unblock_all_btn, L->btn_bluetooth_unblock_all);

    /* Boton "Buscar redes" dentro de Sysinfo > Update (fila SSID + boton,
     * ver create_panel_sysinfo_update() — oculta hasta activar el WiFi) */
    CLBL(objects.update_wifi_edit_btn, L->btn_wifi_scan);

    /* Sysinfo - Update nav button + panel (solo el titulo, child(0), se
     * accede por indice; el resto de textos que dependen de estado que solo
     * main.c conoce se resuelven en hmi_extra_panels_apply_lang()). */
    CLBL(objects.sysinfo_btn_update, L->nav_update);
    if (objects.sysinfo_content_update) {
        lv_obj_t *panel = objects.sysinfo_content_update;
        lv_obj_t *title = lv_obj_get_child(panel, 0);
        if (title) lv_label_set_text(title, L->title_update);
        // Texto de "Network: <SSID>" (SSID real, no fijo): solo main.c sabe
        // cual es y si esta conectado ahora mismo — ver hmi_extra_panels_apply_lang().
    }
    if (objects.update_duration_note) lv_label_set_text(objects.update_duration_note, L->lbl_update_duration_note);

    /* Overlay "Actualizando..." de la descarga OTA (reusa lbl_updating) */
    if (objects.ota_progress_label) lv_label_set_text(objects.ota_progress_label, L->lbl_updating);

    hmi_extra_panels_apply_lang();
}

#undef LBL
#undef CLBL
