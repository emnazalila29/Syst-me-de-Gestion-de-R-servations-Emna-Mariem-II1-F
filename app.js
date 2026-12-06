const $ = id => document.getElementById(id);

const defaultRooms = [
  { id: 1, name: "Salle Horizon", capacity: 12, rate: 45, equip: "Projecteur · Tableau" },
  { id: 2, name: "Salle Focus", capacity: 4, rate: 25, equip: "Wi-Fi · Écran" },
  { id: 3, name: "Salle Créative", capacity: 20, rate: 60, equip: "Tableau · Visioconférence" }
];

let rooms = JSON.parse(localStorage.getItem("roomly_rooms") || "null") || defaultRooms;
let bookings = JSON.parse(localStorage.getItem("roomly_bookings") || "[]");
let waitingList = JSON.parse(localStorage.getItem("roomly_waiting") || "[]");

function persist() {
  localStorage.setItem("roomly_rooms", JSON.stringify(rooms));
  localStorage.setItem("roomly_bookings", JSON.stringify(bookings));
}

function saveWaitingList() {
  localStorage.setItem("roomly_waiting", JSON.stringify(waitingList));
}

function euro(n) { return Number(n).toFixed(2) + " DT"; }
function selectedRoom() { return rooms.find(r => r.id === Number($("room").value)); }
function datePretty(d) { return d ? d.split("-").reverse().join("/") : ""; }

function fillHours() {
  $("start").innerHTML = "";
  $("end").innerHTML = "";
  for (let h = 0; h <= 23; h++) $("start").add(new Option(String(h).padStart(2, "0") + ":00", h));
  for (let h = 1; h <= 24; h++) $("end").add(new Option(String(h).padStart(2, "0") + ":00", h));
  $("start").value = "9";
  $("end").value = "10";
}

function esc(s) {
  return String(s).replace(/[&<>"']/g, c => ({
    "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;"
  }[c]));
}

function renderRooms() {
  $("roomCards").innerHTML = rooms.map((r, i) => `
    <article class="room-card">
      <div class="room-art"><span>0${i + 1}</span></div>
      <div class="room-content">
        <h3>${esc(r.name)}</h3>
        <p>${esc(r.equip || "Espace professionnel")}</p>
        <div class="room-meta"><span>♙ ${r.capacity} personnes</span><strong>${euro(r.rate)}/h</strong></div>
      </div>
    </article>`).join("");

  const old = $("room").value;
  $("room").innerHTML = rooms.map(r =>
    `<option value="${r.id}">${esc(r.name)} — ${r.rate} DT/h (${r.capacity} places)</option>`
  ).join("");
  if (rooms.some(r => String(r.id) === old)) $("room").value = old;
}

function updateQuote() {
  const r = selectedRoom();
  const a = Number($("start").value);
  const b = Number($("end").value);
  const hours = Math.max(0, b - a);
  $("total").innerHTML = euro(r ? hours * r.rate : 0).replace(" DT", "") + " <small>DT</small>";
  $("people").max = r ? r.capacity : 1;
}

function overlap(roomId, date, start, end, except = -1) {
  return bookings.some(x =>
    x.id !== except &&
    Number(x.roomId) === Number(roomId) &&
    x.date === date &&
    Number(start) < Number(x.end) &&
    Number(end) > Number(x.start)
  );
}

function renderBookings() {
  $("reservationRows").innerHTML = bookings.length
    ? bookings.slice().reverse().map(b => `
        <div class="reservation-row">
          <span><b>#${b.id} ${esc(b.client)}</b><br>${esc(b.roomName)}</span>
          <span>${datePretty(b.date)}<br>${String(b.start).padStart(2, "0")}:00–${String(b.end).padStart(2, "0")}:00</span>
          <span>${b.people} pers.<br><b>${euro(b.total)}</b></span>
          <button class="text-btn" data-cancel="${b.id}">Annuler</button>
        </div>`).join("")
    : "<p class='empty-preview'>Aucune réservation pour le moment. Utilisez le formulaire ci-dessus.</p>";

  $("statCount").textContent = bookings.length;
  $("heroCount").textContent = bookings.length;

  const revenue = bookings.reduce((s, b) => s + b.total, 0);
  $("statRevenue").textContent = euro(revenue);
  $("heroRevenue").innerHTML = revenue.toFixed(2) + " <i>DT</i>";

  const freq = {};
  bookings.forEach(b => freq[b.roomName] = (freq[b.roomName] || 0) + 1);
  const popular = Object.entries(freq).sort((a, b) => b[1] - a[1])[0];
  $("statPopular").textContent = popular ? popular[0] : "—";

  const next = bookings.slice().sort((a, b) =>
    (a.date + String(a.start).padStart(2, "0")).localeCompare(b.date + String(b.start).padStart(2, "0"))
  )[0];
  $("nextReservation").textContent = next
    ? `${next.roomName} · ${datePretty(next.date)} · ${next.start}:00 — ${next.end}:00`
    : "Vos réservations apparaîtront ici après confirmation.";
}

// Ajouter une demande à la fin de la file FIFO
function ajouterAttente(client, roomId, roomName, date, start, end, people) {
  const demande = {
    id: Date.now(),
    client,
    roomId,
    room: roomName,
    date,
    start,
    end,
    people
  };
  waitingList.push(demande);
  saveWaitingList();
  afficherFileAttente();
}

// Afficher la file FIFO
function afficherFileAttente() {
  const tbody = $("waitingRows");
  if (!tbody) return;

  tbody.innerHTML = "";
  waitingList.forEach((demande, index) => {
    const ligne = document.createElement("tr");
    ligne.innerHTML = `
      <td>${index + 1}</td>
      <td>${esc(demande.client)}</td>
      <td>${esc(demande.room)}</td>
      <td>${esc(demande.date)}</td>
      <td>${demande.start}</td>
      <td>${demande.end}</td>
      <td>${demande.people}</td>
    `;
    tbody.appendChild(ligne);
  });
}

// DEQUEUE : promouvoir les demandes compatibles dans l'ordre FIFO
function promouvoirDepuisAttente() {
  const promues = [];

  for (let i = 0; i < waitingList.length; i++) {
    const d = waitingList[i];
    const r = rooms.find(x =>
      (d.roomId !== undefined && d.roomId !== null && d.roomId !== "" && x.id === Number(d.roomId)) ||
      x.name === d.room
    );
    if (!r) continue;

    const start = Number(d.start);
    const end = Number(d.end);
    const people = Number(d.people);

    if (people < 1 || people > r.capacity) continue;
    if (overlap(r.id, d.date, start, end)) continue;

    waitingList.splice(i, 1);
    i--;

    const nouvelle = {
      id: bookings.reduce((m, x) => Math.max(m, x.id), 0) + 1,
      client: d.client,
      roomId: r.id,
      roomName: r.name,
      date: d.date,
      start,
      end,
      people,
      rate: r.rate,
      total: (end - start) * r.rate
    };

    bookings.push(nouvelle);
    promues.push(nouvelle);
  }

  return promues;
}

// DEQUEUE manuel : retirer le premier client
function traiterPremierAttente() {
  if (waitingList.length === 0) {
    alert("La file d'attente est vide !");
    return null;
  }
  const premier = waitingList.shift();
  saveWaitingList();
  afficherFileAttente();
  return premier;
}

function msg(t) { $("formMessage").textContent = t; }

$("bookingForm").addEventListener("submit", e => {
  e.preventDefault();
  const r = selectedRoom();
  const client = $("client").value.trim();
  const date = $("date").value;
  const start = Number($("start").value);
  const end = Number($("end").value);
  const people = Number($("people").value);

  if (!r || !client || !date) { msg("Complétez tous les champs obligatoires."); return; }
  if (end <= start) { msg("L'heure de fin doit être après l'heure de début."); return; }
  if (people < 1 || people > r.capacity) {
    msg(`Capacité dépassée : cette salle accepte ${r.capacity} personnes maximum.`);
    return;
  }

  if (overlap(r.id, date, start, end)) {
    ajouterAttente(client, r.id, r.name, date, start, end, people);
    msg("⚠ Salle indisponible ! Votre demande a été ajoutée à la file d'attente.");
    $("bookingForm").reset();
    $("date").value = new Date().toISOString().slice(0, 10);
    $("people").value = 4;
    fillHours();
    updateQuote();
    return;
  }

  const b = {
    id: bookings.reduce((m, x) => Math.max(m, x.id), 0) + 1,
    client,
    roomId: r.id,
    roomName: r.name,
    date,
    start,
    end,
    people,
    rate: r.rate,
    total: (end - start) * r.rate
  };

  bookings.push(b);
  persist();
  renderBookings();
  msg(`✓ Réservation #${b.id} confirmée ! Montant total : ${euro(b.total)}.`);
  $("bookingForm").reset();
  $("date").value = new Date().toISOString().slice(0, 10);
  $("people").value = 4;
  fillHours();
  updateQuote();
});

$("room").addEventListener("change", updateQuote);
$("start").addEventListener("change", () => {
  if (Number($("end").value) <= Number($("start").value)) {
    $("end").value = Math.min(24, Number($("start").value) + 1);
  }
  updateQuote();
});
$("end").addEventListener("change", updateQuote);

$("roomForm").addEventListener("submit", e => {
  e.preventDefault();
  const name = $("newRoomName").value.trim();
  const capacity = Number($("newRoomCapacity").value);
  const rate = Number($("newRoomRate").value);
  if (!name || capacity < 1 || rate < 0) return;

  const existe = rooms.some(r => r.name.trim().toLowerCase() === name.toLowerCase());
  if (existe) {
    alert("Nom de salle déjà existant.");
    msg("⚠ Ce nom de salle existe déjà.");
    return;
  }

  
  rooms.push({
    id: Math.max(0, ...rooms.map(r => r.id)) + 1,
    name,
    capacity,
    rate,
    equip: $("newRoomEquip").value || "Équipements à préciser"
  });
  persist();
  renderRooms();
  updateQuote();
  e.target.reset();
  msg("Salle ajoutée avec succès.");
});

$("reservationRows").addEventListener("click", e => {
  const id = Number(e.target.dataset.cancel);
  if (!id || !confirm("Annuler cette réservation ?")) return;

  const annulee = bookings.find(b => b.id === id);
  if (!annulee) return;

  bookings = bookings.filter(b => b.id !== id);
  const promues = promouvoirDepuisAttente();

  persist();
  saveWaitingList();
  renderBookings();
  afficherFileAttente();

  if (promues.length > 0) {
    const noms = promues.map(b => `${b.client} (#${b.id})`).join(", ");
    msg(`✓ Réservation #${id} annulée. Place attribuée depuis la file d'attente à : ${noms}.`);
  } else {
    msg(`Réservation #${id} annulée.`);
  }
});

$("invoiceBtn").addEventListener("click", () => {
  const b = bookings[bookings.length - 1];
  if (!b) { alert("Aucune réservation à facturer."); return; }
  const text = `FACTURE ROOMLY\nRéservation: #${b.id}\nClient: ${b.client}\nSalle: ${b.roomName}\nDate: ${b.date}\nHoraire: ${b.start}:00 - ${b.end}:00\nDurée: ${b.end - b.start} h\nTarif: ${b.rate} DT/h\nTOTAL: ${b.total.toFixed(2)} DT`;
  download(text, `facture-${b.id}.txt`);
});

$("exportBtn").addEventListener("click", () => {
  const csv = "ID;Client;Salle;Date;Debut;Fin;Personnes;Tarif;Montant\n" +
    bookings.map(b => [b.id, b.client, b.roomName, b.date, b.start, b.end, b.people, b.rate, b.total].join(";")).join("\n");
  download(csv, "reservations.csv");
});

$("clearBtn").addEventListener("click", () => {
  if (confirm("Effacer les réservations et rétablir les salles de démonstration ?")) {
    rooms = defaultRooms.map(x => ({ ...x }));
    bookings = [];
    waitingList = [];
    persist();
    saveWaitingList();
    renderRooms();
    renderBookings();
    afficherFileAttente();
    updateQuote();
  }
});

function download(content, name) {
  const blob = new Blob([content], { type: "text/plain;charset=utf-8" });
  const url = URL.createObjectURL(blob);
  const a = document.createElement("a");
  a.href = url;
  a.download = name;
  a.click();
  URL.revokeObjectURL(url);
}

// Initialisation
fillHours();
$("date").min = new Date().toISOString().slice(0, 10);
$("date").value = $("date").min;
renderRooms();
if (promouvoirDepuisAttente().length > 0) {
  persist();
  saveWaitingList();
}
renderBookings();
afficherFileAttente();
updateQuote();