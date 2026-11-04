
import hypermedia.net.*;
import java.util.HashMap;

UDP udp;

HashMap<String, Sensor> sensores = new HashMap<String, Sensor>();

void setup() {
  size(1000, 500);
  udp = new UDP(this, 4210);
  udp.listen(true);
}

void receive(byte[] data, String ip, int port) {

  String mensaje = new String(data).trim();
  String[] partes = split(mensaje, ',');

  if (partes.length != 2) return;

  String mac = trim(partes[0]);

  try {
    float valor = float(trim(partes[1]));

    if (!sensores.containsKey(mac)) {
      sensores.put(mac, new Sensor(mac));
      println("Nuevo dispositivo: " + mac);
    }

    synchronized(sensores) {
      sensores.get(mac).update(valor);
    }

  } catch(Exception e) {
    println("Error: " + mensaje);
  }
}

void draw() {

  background(20);

  fill(255);
  textSize(22);
  text("PULSE SENSOR - TIEMPO REAL", 30, 35);

  synchronized(sensores) {

    int index = 0;

    for (Sensor s : sensores.values()) {

      if (index == 0) {
        s.display(0);
      } else {
        fill(255);
        text("ESP32: " + s.mac, 30, 70 + index * 30);
        text("Lectura: " + s.valorSensor, 30, 90 + index * 30);
      }

      index++;
    }
  }
}

class Sensor {

  String mac;

  float[] señal = new float[800];
  float[] muestras = new float[5];
  int indice = 0;
  int contador = 0;

  float valorSensor = 0;

  float minimo = 4095;
  float maximo = 0;

  Sensor(String mac) {
    this.mac = mac;
  }

  void update(float valor) {

    // Guardar lectura original
    valorSensor = valor;
  
    // Media movil de 5 muestras
    muestras[indice] = valor;
  
    indice = (indice + 1) % muestras.length;
  
    if (contador < muestras.length) {
      contador++;
    }
  
    float suma = 0;
  
    for (int i = 0; i < contador; i++) {
      suma += muestras[i];
    }
  
    float filtrado = suma / contador;
  
    // Dibujar señal suavizada
    for (int i = 0; i < señal.length - 1; i++) {
      señal[i] = señal[i + 1];
    }
  
    señal[señal.length - 1] = filtrado;
  
    minimo = min(minimo, filtrado);
    maximo = max(maximo, filtrado);
}

  void display(int unused) {

    fill(255);
    textSize(14);

    text("ESP32: " + mac, 30, 70);
    text("Lectura: " + valorSensor, 30, 95);
    text("Minimo: " + minimo, 30, 120);
    text("Maximo: " + maximo, 30, 145);

    stroke(0, 255, 150);
    strokeWeight(2);
    noFill();

    beginShape();

    for (int i = 0; i < señal.length; i++) {

      float y = map(
        señal[i],
        1791,
        1936,
        height - 100,
        180
      );

      vertex(i, y);
    }

    endShape();
  }
}
