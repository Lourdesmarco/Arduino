
import hypermedia.net.*;
import java.util.HashMap;
import java.util.ArrayList;

UDP udp;

HashMap<String, Emitter> emitters =
  new HashMap<String, Emitter>();

ArrayList<Ripple> ondas =
  new ArrayList<Ripple>();

Object lock = new Object();

void setup() {
  size(1100, 750);
  smooth(8);

  udp = new UDP(this, 4210);
  udp.listen(true);
}

void receive(byte[] data, String ip, int port) {

  String mensaje = new String(data).trim();
  String[] partes = split(mensaje, ',');

  if (partes.length != 2) return;

  String id = trim(partes[0]);

  try {
    int valor = int(trim(partes[1]));

    synchronized(lock) {

      // Crear emisor solo la primera vez
      if (!emitters.containsKey(id)) {

        float x = random(100, width - 100);
        float y = random(100, height - 100);

        emitters.put(id, new Emitter(id, x, y));

        println("Nuevo emisor: " + id);
      }

      Emitter emisor = emitters.get(id);

      // Procesar lectura
      boolean latido = emisor.process(valor, millis());

      // Generar onda en su posicion fija
      if (latido) {
        ondas.add(new Ripple(emisor.x, emisor.y));
      }
    }

  } catch(Exception e) {
    println("Error al interpretar paquete");
  }
}

void draw() {

  background(5, 8, 16);

  synchronized(lock) {

    // Dibujar ondas
    for (int i = ondas.size() - 1; i >= 0; i--) {

      Ripple onda = ondas.get(i);

      onda.update();
      onda.display();

      if (onda.finished()) {
        ondas.remove(i);
      }
    }

    // Dibujar emisores
    for (Emitter e : emitters.values()) {
      e.display();
    }
  }
}


// =================================
// EMISOR ESP32
// =================================

class Emitter {

  String id;

  float x, y;

  float baseline = 0;
  float envelope = 0;

  float peak = 0;

  boolean initialized = false;
  boolean trackingPeak = false;

  int lastBeat = 0;
  int beatCount = 0;

  Emitter(String id, float x, float y) {
    this.id = id;
    this.x = x;
    this.y = y;
  }

  boolean process(int value, int now) {

    if (!initialized) {
      baseline = value;
      initialized = true;
      return false;
    }

    // Seguimiento del nivel medio
    baseline += 0.005 * (value - baseline);

    // Extraer señal variable
    float signal = value - baseline;

    // Envolvente de amplitud
    envelope += 0.03 * (abs(signal) - envelope);

    // Umbral adaptativo
    float threshold = max(12, envelope * 1.2);

    boolean beatDetected = false;

    // Inicio de un posible latido
    if (!trackingPeak && signal > threshold) {

      trackingPeak = true;
      peak = signal;
    }

    if (trackingPeak) {

      // Buscar el maximo
      if (signal > peak) {
        peak = signal;
      }

      // Detectar cuando la señal desciende
      if (signal < peak * 0.65) {

        trackingPeak = false;

        // Evitar falsos picos pequeños
        if (peak > 25 && now - lastBeat > 350) {

          lastBeat = now;
          beatCount++;

          beatDetected = true;

          println(id + " - LATIDO " + beatCount);
        }
      }
    }

    return beatDetected;
  }

  void display() {

    // Punto de origen
    noStroke();

    fill(40, 180, 220, 25);
    ellipse(x, y, 35, 35);

    fill(100, 220, 255);
    ellipse(x, y, 7, 7);

    // Identificador
    fill(180);
    textAlign(CENTER);
    textSize(12);
    text(id, x, y + 28);
  }
}


// =================================
// ONDA EXPANSIVA
// =================================

class Ripple {

  float x, y;

  float radius = 3;
  float opacity = 230;

  Ripple(float x, float y) {
    this.x = x;
    this.y = y;
  }

  void update() {

    radius += 2.0;
    opacity -= 1.2;
  }

  void display() {

    noFill();

    stroke(70, 200, 255, opacity);
    strokeWeight(1.8);

    ellipse(x, y, radius * 2, radius * 2);
  }

  boolean finished() {
    return opacity <= 0;
  }
}
