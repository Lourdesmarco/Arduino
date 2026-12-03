
const API = "/api";

async function request(path, options = {}) {
  const response = await fetch(`${API}${path}`, options);

  if (!response.ok) {
    throw new Error("Error comunicando con la luminaria");
  }

  return response.json();
}

export const getStatus = () => request("/status");

export const getConfig = () => request("/config");

export const saveConfig = (config) =>
  request("/config", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(config)
  });

export const syncTime = () =>
  request("/time", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify({
      timestamp: Math.floor(Date.now() / 1000)
    })
  });

export const setLight = (state) =>
  request("/light", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ state })
  });
