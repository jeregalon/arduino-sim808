#include <SoftwareSerial.h>
#include "secrets.h"

// Define los pines RX y TX para la conexión con sim808
int TX_PIN = 7;
int RX_PIN = 8;

// Inicializa el puerto serial para sim808
SoftwareSerial sim808(TX_PIN, RX_PIN);

String numeroTelefono = secretNumber; 
bool smsReady = false;
bool smsConfigured = false;
bool messageSent = false;

enum STATE {
  ESPERANDO,
  SIM_BLOQUEADA,
  SIM_DESBLOQUEADA,
  ESPERANDO_ACCION,
  ENVIANDO_SMS,
  LLAMANDO
};

STATE state = ESPERANDO;

void enviarComando(String comando) {
    sim808.println(comando);
    if (state != ESPERANDO_ACCION && state != ENVIANDO_SMS && state != LLAMANDO) { // para no autodoxearme
      Serial.print("Enviado al sim808: ");
      Serial.println(comando);
    }
    delay(1000);
}

String respuestaSIM() {
  if (sim808.available()) {
    String response = sim808.readString();
    if (state != ESPERANDO_ACCION && state != ENVIANDO_SMS && state != LLAMANDO) { // para no autodoxearme
      Serial.print("Respuesta del sim808: ");
      Serial.println(response);
    }
    return response;
  } else {
    return "";
  }
  delay(400);
}

void SendMessage() {
  enviarComando("AT+CSMP=17,167,0,0"); // Configurando parámetros de SMS
  delay(100);
  enviarComando("AT+CMGF=1\r"); // Configura el SIM808 en modo SMS
  delay(400);

  Serial.println("Enviando sms");
  
  String inicioComando = "AT+CMGS=\"";  // Comando para enviar el SMS. 
                                        // Luego de él se espera el número telefónico entre comillas
  String finComando = "\"";
  String comandoSMS = inicioComando + secretNumber + finComando;
  enviarComando(comandoSMS);
  delay(300);
  
  String textoMensaje = "Hola desde una SIM808"; // Se envía el texto del mensaje
  String finMensaje = String((char)26); //Termina de enviar el mensaje con Ctrl+Z, ASCII=26
  String mensaje = textoMensaje + finMensaje;
  enviarComando(mensaje);
  delay(200);

  messageSent = true;
  
  delay(1000);
}

void MakeCall() {
  String inicioComando = "ATD";
  String finComando = ";";
  String comandoLlamar = inicioComando + secretNumber + finComando;
  enviarComando(comandoLlamar);
  Serial.println("Calling  ");
  delay(1000);
}

void setup() {
  // Inicia la comunicación serial con el PC a 9600 baudios
  Serial.begin(9600);
  // Inicia la comunicación serial con el sim808 a 9600 baudios
  sim808.begin(9600);

  Serial.println("Escribe los comandos AT en el Monitor Serial.");
}

void loop() {

  switch (state) {
    case ESPERANDO: {
      enviarComando("AT+CPIN?");
      String respSIM = respuestaSIM();
      if (respSIM == "" || respSIM.indexOf("ERROR") != -1) {
        state = ESPERANDO;
      } else if (respSIM.indexOf("+CPIN: SIM PIN") != -1) {
        state = SIM_BLOQUEADA;
      } else if (respSIM.indexOf("+CPIN: READY") != -1) {
        state = SIM_DESBLOQUEADA;
      }
      break;
    }

    case SIM_BLOQUEADA: {
      String inicioComando = "AT+CPIN=\"";
      String finComando = "\"";
      String comandoDesbloquear = inicioComando + secretPin + finComando;
      enviarComando(comandoDesbloquear);

      String respSIM = respuestaSIM();
      if (respSIM == "" || respSIM.indexOf("ERROR") != -1) {
        state = ESPERANDO;
      } else if (respSIM.indexOf("+CPIN: READY") != -1) {
        state = SIM_DESBLOQUEADA;
      }
      break;
    }
    
    case SIM_DESBLOQUEADA: {
      Serial.println("Enter character for control option:");
      // Serial.println("h : to disconnect a call");
      // Serial.println("i : to receive a call");
      Serial.println("s : to send message");
      Serial.println("c : to make a call");  
      // Serial.println("e : to redial");
      Serial.println();
      delay(100);
      state = ESPERANDO_ACCION;
      break;
    }

    case ESPERANDO_ACCION: {
      if (Serial.available()) {
        switch(Serial.read()) {
          case 's':
            SendMessage();
            state = ENVIANDO_SMS;
            break;
          case 'c':
            MakeCall();
            state = LLAMANDO;
            break;
          // case 'h':
          //   HangupCall();
          //   break;
          // case 'e':
          //   RedialCall();
          //   break;
          // case 'i':
          //   ReceiveCall();
          //   break;
          default:
            state = ESPERANDO_ACCION;
            break;
        }
      }
      break;
    }

    case ENVIANDO_SMS: {
      if (!messageSent) state = ENVIANDO_SMS;
      else state = SIM_DESBLOQUEADA;
      break;
    }

    case LLAMANDO: {
      String respSIM = respuestaSIM();
      if (respSIM.indexOf("NO CARRIER") == -1) state = LLAMANDO;
      else state = SIM_DESBLOQUEADA;
      break;
    }
  }
}
