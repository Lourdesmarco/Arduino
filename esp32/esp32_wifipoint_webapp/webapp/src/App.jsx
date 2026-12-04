
import { useEffect, useState } from "react";
import {
  getConfig,
  getStatus,
  saveConfig,
  syncTime
} from "./services/esp32";

import "./styles.css";

const weekdays = [
  "L", "M", "X", "J", "V", "S", "D"
];

export default function App() {
  const [config, setConfig] = useState({
    enabled: true,
    timeoutMinutes: 10,
    schedules: []
  });

  const [status, setStatus] = useState(null);
  const [connected, setConnected] = useState(false);
  const [time, setTime] = useState("09:00");
  const [days, setDays] = useState([1, 2, 3, 4, 5]);
  const [message, setMessage] = useState("");

  function normalizeConfig(newConfig) {
    const cfg = newConfig && typeof newConfig === "object" ? newConfig : {};
    return {
      ...cfg,
      enabled: cfg.enabled ?? true,
      timeoutMinutes: cfg.timeoutMinutes ?? 10,
      schedules: Array.isArray(cfg.schedules) ? cfg.schedules : [],
    };
  }

  async function refreshAll() {
    try {
      const [newConfig, newStatus] = await Promise.all([
        getConfig(),
        getStatus()
      ]);
      setConfig(normalizeConfig(newConfig));
      setStatus(newStatus);
      setConnected(true);
    } catch {
      setConnected(false);
    }
  }

  async function refreshStatus() {
    try {
      const newStatus = await getStatus();
      setStatus(newStatus);
      setConnected(true);
    } catch {
      setConnected(false);
    }
  }

  useEffect(() => {
    async function initialize() {
      try {
        await refreshAll();
        await syncTime();
        await refreshAll();
      } catch {
        setConnected(false);
      }
    }

    initialize();

    const interval = setInterval(refreshStatus, 5000);

    return () => clearInterval(interval);
  }, []);

  function toggleDay(day) {
    setDays(current =>
      current.includes(day)
        ? current.filter(d => d !== day)
        : [...current, day].sort()
    );
  }

  function addSchedule() {
    if (!days.length) {
      setMessage("Selecciona al menos un día");
      return;
    }

    if (config.schedules.some(s => s.time === time &&
        s.days.some(d => days.includes(d)))) {
      setMessage("Ya existe una programación coincidente");
      return;
    }

    setConfig(current => ({
      ...current,
      schedules: [
        ...current.schedules,
        {
          id: Math.max(0, ...current.schedules.map(s => s.id)) + 1,
          time,
          days: [...days],
          enabled: true
        }
      ]
    }));

    setMessage("");
  }

  async function handleSave() {
    try {
      await saveConfig(config);
      await syncTime();
      await refreshAll();
      setMessage("Configuración guardada correctamente");
    } catch {
      setMessage("No se pudo guardar la configuración");
    }
  }

  function removeSchedule(id) {
    setConfig(current => ({
      ...current,
      schedules: current.schedules.filter(s => s.id !== id)
    }));
  }

  return (
    <main className="container">

      <header>
        <div>
          <small>SMART LIGHTING</small>
          <h1>Mi luminaria</h1>
        </div>

        <span className={connected ? "online" : "offline"}>
          {connected ? "Conectada" : "Desconectada"}
        </span>
      </header>

      <section className="card">
        <h2>Estado de la luminaria</h2>

        <h3>
          {status?.light ? "💡 Encendida" : "Apagada"}
        </h3>

        <p>
          {status?.scheduleActive
            ? "Programación en ejecución"
            : "Esperando próxima programación"}
        </p>

        <p>
          {status?.clockConfigured
            ? "Reloj sincronizado"
            : "Reloj pendiente de sincronización"}
        </p>
      </section>

      <section className="card">
        <h2>Programaciones</h2>

        {config.schedules.map(schedule => (
          <div className="schedule" key={schedule.id}>
            <div>
              <strong>{schedule.time}</strong>
              <p>
                {schedule.days
                  .map(day => weekdays[day - 1])
                  .join(" · ")}
              </p>
            </div>

            <button
              className="remove"
              onClick={() => removeSchedule(schedule.id)}
            >
              Eliminar
            </button>
          </div>
        ))}

        <h3>Nueva programación</h3>

        <label>Hora de encendido</label>

        <input
          type="time"
          value={time}
          onChange={e => setTime(e.target.value)}
        />

        <label>Días de funcionamiento</label>

        <div className="days">
          {weekdays.map((day, index) => (
            <button
              key={day}
              className={days.includes(index + 1) ? "selected" : ""}
              onClick={() => toggleDay(index + 1)}
            >
              {day}
            </button>
          ))}
        </div>

        <button onClick={addSchedule}>
          Añadir programación
        </button>
      </section>

      <section className="card">
        <h2>Tiempo máximo encendida</h2>

        <p>
          La luz se apaga al detectar presencia o al superar este tiempo.
        </p>

        <div className="timeout">
          <input
            type="number"
            min="1"
            max="1440"
            value={config.timeoutMinutes}
            onChange={e =>
              setConfig(current => ({
                ...current,
                timeoutMinutes: Number(e.target.value)
              }))
            }
          />

          <span>minutos</span>
        </div>
      </section>

      <button
        className="save"
        disabled={!connected}
        onClick={handleSave}
      >
        Guardar configuración
      </button>

      {message && <p className="message">{message}</p>}

    </main>
  );
}
