(function () {
  'use strict';

  const STORAGE_KEY = 'metroBusData_v1';
  const SESSION_KEY = 'metroBusSession_v1';
  const ROWS = 10;
  const COLS = 4;
  const MAX_ROUTES = 10;
  const MAX_USERS = 100;
  const BOOKING_CAP = 200;
  const SEAT_CAP = ROWS * COLS;
  const COLS_LETTERS = ['A', 'B', 'C', 'D'];
  const root = document.getElementById('root');

  function esc(s) {
    return String(s == null ? '' : s).replace(/[&<>"']/g, function (c) {
      return { '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c];
    });
  }

  // Simple educational hash: each character's ASCII code + 7, dash-separated.
  function simpleHash(pass) {
    let out = '';
    for (let i = 0; i < pass.length; i++) out += (pass.charCodeAt(i) + 7) + '-';
    return out;
  }

  // Legacy +3 shift encoding (older data files).
  function encodePass(p) {
    let out = '';
    for (let i = 0; i < p.length; i++) out += String.fromCharCode(p.charCodeAt(i) + 3);
    return out;
  }

  function todayStr() {
    const d = new Date();
    const p = function (n) { return String(n).padStart(2, '0'); };
    return d.getFullYear() + '-' + p(d.getMonth() + 1) + '-' + p(d.getDate());
  }

  function calcFare(fare, count, student) {
    const raw = fare * count * (student ? 0.80 : 1.0);
    return Math.round(raw * 100) / 100;
  }

  function formatRefund(totalFare) {
    return 'Rs ' + (totalFare * 0.80).toFixed(1);
  }

  function emptySeats() {
    const seats = [];
    for (let r = 0; r < MAX_ROUTES; r++) {
      const rows = [];
      for (let i = 0; i < ROWS; i++) rows.push(['F', 'F', 'F', 'F']);
      seats.push(rows);
    }
    return seats;
  }

  function emptySelection() {
    const sel = [];
    for (let i = 0; i < ROWS; i++) sel.push([false, false, false, false]);
    return sel;
  }

  function seedData() {
    const seats = emptySeats();
    // Pre-booked seats in the original seats.txt (columns C and D).
    [[0, 2], [0, 3], [1, 1], [1, 2], [1, 3], [2, 2], [2, 3]].forEach(function (pair) {
      seats[pair[0]][pair[1]][2] = 'B';
      seats[pair[0]][pair[1]][3] = 'B';
    });
    return {
      users: [
        { passengerId: 1001, name: 'Ali Khan', username: 'ali', password: '104-115-112-56-57-58-', cnic: '0000000000001', category: 'Student' },
        { passengerId: 1002, name: 'Sara Ahmed', username: 'sara', password: '122-104-121-104-56-57-58-', cnic: '0000000000002', category: 'Standard' },
        { passengerId: 1003, name: 'Demo User', username: 'demo', password: '107-108-116-118-56-57-58-', cnic: '0000000000003', category: 'Student' },
        { passengerId: 1004, name: 'rehan', username: 'rehan', password: '121-108-111-104-117-56-57-58-', cnic: '3333333333333', category: 'Student' },
        { passengerId: 1005, name: 'ali', username: 'ali123', password: '56-57-58-', cnic: '4444444444444', category: 'Standard' },
        { passengerId: 1006, name: 'user', username: 'user123', password: '124-122-108-121-56-57-58-', cnic: '3333333333333', category: 'Student' },
        { passengerId: 1007, name: 'user', username: 'user321', password: '56-57-58-', cnic: '2222222222222', category: 'Standard' }
      ],
      routes: [
        { id: 1, from: 'Saddar', to: 'Pak Secretariat', time: '08:00', busNo: 'MB-101', seats: 40, fare: 30 },
        { id: 2, from: 'Pak Secretariat', to: 'Saddar', time: '09:00', busNo: 'MB-102', seats: 40, fare: 30 },
        { id: 3, from: 'Saddar', to: 'Faizabad', time: '10:30', busNo: 'MB-103', seats: 40, fare: 25 },
        { id: 4, from: 'Faizabad', to: 'Saddar', time: '12:00', busNo: 'MB-104', seats: 40, fare: 25 },
        { id: 5, from: 'Saddar', to: 'Pak Secretariat', time: '17:00', busNo: 'MB-105', seats: 40, fare: 30 }
      ],
      seats: seats,
      bookings: [
        { ticketNo: 5001, passengerId: 1004, routeId: 1, seatCount: 4, seatLabels: 'D2,C3,D3,C4', totalFare: 96, status: 'Cancelled', date: '2026-12-19' },
        { ticketNo: 5002, passengerId: 1004, routeId: 1, seatCount: 2, seatLabels: 'C4,D4', totalFare: 48, status: 'Active', date: '2026-12-19' },
        { ticketNo: 5003, passengerId: 1005, routeId: 1, seatCount: 2, seatLabels: 'C3,D3', totalFare: 60, status: 'Active', date: '2026-12-19' },
        { ticketNo: 5004, passengerId: 1006, routeId: 2, seatCount: 4, seatLabels: 'C2,D2,C3,D3', totalFare: 96, status: 'Active', date: '2026-12-19' },
        { ticketNo: 5005, passengerId: 1006, routeId: 3, seatCount: 4, seatLabels: 'C3,D3,C4,D4', totalFare: 80, status: 'Active', date: '2026-12-19' },
        { ticketNo: 5006, passengerId: 1007, routeId: 2, seatCount: 2, seatLabels: 'C4,D4', totalFare: 60, status: 'Active', date: '2026-12-19' }
      ]
    };
  }

  function loadStoredData() {
    try {
      const raw = localStorage.getItem(STORAGE_KEY);
      if (!raw) return null;
      const d = JSON.parse(raw);
      if (!d || !Array.isArray(d.users) || !Array.isArray(d.routes) || !Array.isArray(d.seats) || !Array.isArray(d.bookings)) return null;
      const seats = emptySeats();
      for (let r = 0; r < MAX_ROUTES; r++) {
        for (let i = 0; i < ROWS; i++) {
          for (let j = 0; j < COLS; j++) {
            const row = d.seats[r] && d.seats[r][i];
            const ch = (typeof row === 'string') ? row[j] : (row ? row[j] : 'F');
            seats[r][i][j] = ch === 'B' ? 'B' : 'F';
          }
        }
      }
      return { users: d.users, routes: d.routes, seats: seats, bookings: d.bookings };
    } catch (e) {
      return null;
    }
  }

  let data = loadStoredData() || seedData();

  function saveData() {
    try {
      localStorage.setItem(STORAGE_KEY, JSON.stringify({
        version: 1, users: data.users, routes: data.routes, seats: data.seats, bookings: data.bookings
      }));
    } catch (e) { /* storage unavailable: keep in-memory */ }
  }

  function saveSessionState() {
    try {
      if (app.screen === 'MAIN') {
        localStorage.removeItem(SESSION_KEY);
      } else if (app.screen === 'ADMIN') {
        localStorage.setItem(SESSION_KEY, JSON.stringify({ mode: 'admin' }));
      } else if (app.cur && app.screen !== 'LOGIN' && app.screen !== 'REGISTER') {
        localStorage.setItem(SESSION_KEY, JSON.stringify({ mode: 'passenger', passengerId: app.cur.passengerId }));
      }
    } catch (e) { /* ignore */ }
  }

  let app = {
    screen: 'MAIN',
    msg: 'Welcome to Metro Bus Reservation.',
    msgError: false,
    cur: null,
    actBkg: -1,
    ticketReturn: 'SEATMAP',
    focusBind: null
  };
  let auth = { field: 1, name: '', user: '', pass: '', cnic: '', category: 'Standard', isAdmin: false };
  let mapState = { routeIdx: 0, sel: emptySelection(), selCount: 0, womanChild: false, student: false, isError: false };
  let historyState = { scroll: 0, isError: false, searchQuery: '', searchFocus: false };
  let admin = {
    routeIdx: 0, field: 0, tab: 0, subForm: 0, listOffset: 0,
    fareStr: '', timeStr: '', busNo: '', from: '', to: '', newTime: '', newFare: '',
    isError: false, searchQuery: '', searchFocus: false
  };

  function restoreSession() {
    let s = null;
    try { s = JSON.parse(localStorage.getItem(SESSION_KEY) || 'null'); } catch (e) { s = null; }
    if (!s) return;
    if (s.mode === 'admin') {
      app.screen = 'ADMIN';
      app.msg = 'Administrator session started.';
      app.msgError = false;
    } else if (s.mode === 'passenger') {
      const u = findUserById(s.passengerId);
      if (u) {
        app.cur = u;
        app.screen = 'DASHBOARD';
        app.msg = 'Welcome back, ' + u.name + '.';
        app.msgError = false;
      }
    }
  }

  // ---------- data helpers ----------

  function findUserById(id) {
    return data.users.find(function (u) { return u.passengerId === id; }) || null;
  }

  function freeCount(rIdx) {
    const grid = data.seats[rIdx];
    if (!grid) return 0;
    let n = 0;
    for (let i = 0; i < ROWS; i++) for (let j = 0; j < COLS; j++) if (grid[i][j] === 'F') n++;
    return n;
  }

  function selectedSeatLabels() {
    let out = '';
    for (let i = 0; i < ROWS; i++) {
      for (let j = 0; j < COLS; j++) {
        if (mapState.sel[i][j]) out += (out ? ',' : '') + COLS_LETTERS[j] + (i + 1);
      }
    }
    return out;
  }

  function nextTicketNo() {
    let maxNo = 5000;
    data.bookings.forEach(function (b) { if (b.ticketNo > maxNo) maxNo = b.ticketNo; });
    return maxNo + 1;
  }

  function bookingMatchesSearch(b, query) {
    if (!query) return true;
    const q = String(query).toLowerCase();
    if (String(b.ticketNo).indexOf(q) !== -1) return true;
    const u = findUserById(b.passengerId);
    if (!u) return false;
    if (String(u.name).toLowerCase().indexOf(q) !== -1) return true;
    if (String(u.username).toLowerCase().indexOf(q) !== -1) return true;
    return false;
  }

  function filteredOwnBookings(query) {
    if (!app.cur) return [];
    const uid = app.cur.passengerId;
    const out = [];
    data.bookings.forEach(function (b, idx) {
      if (b.passengerId === uid && bookingMatchesSearch(b, query)) out.push(idx);
    });
    return out;
  }

  function searchPassengerList(query) {
    const q = String(query || '').toLowerCase();
    return data.users.filter(function (u) {
      return String(u.name).toLowerCase().indexOf(q) !== -1;
    });
  }

  function isValidGoodFare(str) {
    if (typeof str !== 'string' || str.length === 0) return null;
    if (!/^\d+$/.test(str)) return null;
    const n = Number(str);
    if (!Number.isFinite(n) || n <= 0 || n > 2147483647) return null;
    return n;
  }

  function isValidDepartureTime(t) {
    if (typeof t !== 'string' || (t.length !== 5 && t.length !== 8)) return false;
    const m = /^(\d{2}):(\d{2})(?: ([AaPp])[Mm])?$/.exec(t);
    if (!m) return false;
    const hh = Number(m[1]);
    const mm = Number(m[2]);
    if (mm < 0 || mm > 59) return false;
    if (t.length === 5) return hh >= 0 && hh <= 23;
    return hh >= 1 && hh <= 12;
  }

  // ---------- alert + header ----------

  function alertHtml() {
    return '<div class="alert' + (app.msgError ? ' error' : '') + '"><span class="dot"></span><span>' + esc(app.msg) + '</span></div>';
  }

  function screenLabel() {
    switch (app.screen) {
      case 'LOGIN': return auth.isAdmin ? 'Admin Login' : 'Passenger Login';
      case 'REGISTER': return 'Create Account';
      case 'DASHBOARD': return 'Dashboard';
      case 'ROUTES': return 'Routes';
      case 'SEATMAP': return 'Seat Map';
      case 'TICKET': return 'E-Ticket';
      case 'MY_TICKETS': return 'My Tickets';
      case 'ADMIN': return 'Admin';
      default: return '';
    }
  }

  function headerHtml() {
    const lbl = screenLabel();
    return '<header class="topbar"><div class="topbar-inner">' +
      '<div style="display:flex;align-items:baseline;flex-wrap:wrap;gap:2px 14px;min-width:0">' +
        '<div class="topbar-title">METRO BUS SEAT RESERVATION</div>' +
        (app.screen !== 'MAIN' ? '<div class="topbar-screen"><span class="sep">|&nbsp;&nbsp;</span>' + esc(lbl) + '</div>' : '') +
      '</div>' +
      (app.screen !== 'MAIN' ? '<button type="button" class="btn btn-secondary btn-sm" data-action="back">Back</button>' : '') +
    '</div><div class="topbar-stripe"></div></header>';
  }

  function footerHtml() {
    return '<footer class="app-footer">' +
      '<span>Metro Bus Seat Reservation System &mdash; browser demo</span>' +
      '<a class="link-btn" href="https://github.com/4bbas7212/Metro-Bus-Seat-Reservation-System-SFML" target="_blank" rel="noopener">Source on GitHub</a>' +
      '<button type="button" class="link-btn" data-action="reset-demo">Reset demo data</button>' +
    '</footer>';
  }

  // ---------- MAIN ----------

  function mainHtml() {
    return '<div class="home-grid">' +
      '<section class="card home-card">' +
        '<div class="stripe"></div>' +
        '<img class="home-banner" src="assets/bus_banner.png" alt="Red Line Metro Bus banner" />' +
        '<h1 class="app-title">Metro Bus Seat Reservation</h1>' +
        '<p class="route-sub">Saddar &nbsp;&rarr;&nbsp; Pak Secretariat</p>' +
        '<div class="info-box">' +
          '<div class="info-gold">24 Stations &nbsp;|&nbsp; 40 Seats per Bus</div>' +
          '<div class="info-sub">Live seat map &nbsp;|&nbsp; Instant e-ticket &nbsp;|&nbsp; 80% refund</div>' +
        '</div>' +
        '<div class="pill-row">' +
          '<span class="pill pill-green">20% STUDENT OFF</span>' +
          '<span class="pill pill-pink">WOMEN / CHILDREN: ROWS 1-2</span>' +
        '</div>' +
        '<p class="fare-note">Standard Fare: Rs.25 - Rs.30 per seat</p>' +
        '<div class="pill-row" style="margin-bottom:0"><span class="pill pill-red">ONLINE METRO BUS</span></div>' +
      '</section>' +
      '<section class="card portal-card">' +
        '<div class="stripe"></div>' +
        '<h2 class="panel-title">Passenger Portal</h2>' +
        '<p class="muted">Choose an option to continue.</p>' +
        '<div class="stack">' +
          '<button type="button" class="btn btn-primary btn-lg btn-block" data-action="open-login" data-admin="0">Passenger Login</button>' +
          '<button type="button" class="btn btn-secondary btn-lg btn-block" data-action="open-register">Create Account</button>' +
          '<button type="button" class="btn btn-secondary btn-lg btn-block" data-action="open-login" data-admin="1">Admin Portal</button>' +
          '<button type="button" class="btn btn-secondary btn-lg btn-block" data-action="exit">Exit</button>' +
        '</div>' +
        '<div class="alert-slot mt">' + alertHtml() + '</div>' +
        '<div class="demo-hint">' +
          '<div class="demo-title">Demo Accounts</div>' +
          '<div>Passenger: <code>ali</code> / <code>ali123</code> (Student)</div>' +
          '<div>Admin: <code>admin</code> / <code>admin123</code></div>' +
        '</div>' +
      '</section>' +
    '</div>';
  }

  // ---------- AUTH ----------

  function inputField(label, bind, value, placeholder, opts) {
    opts = opts || {};
    const type = opts.type || 'text';
    let attrs = '';
    if (opts.maxlength) attrs += ' maxlength="' + opts.maxlength + '"';
    if (opts.inputmode) attrs += ' inputmode="' + opts.inputmode + '"';
    return '<label class="field"><span>' + esc(label) + '</span>' +
      '<input type="' + type + '" data-bind="' + bind + '" value="' + esc(value) + '" placeholder="' + esc(placeholder) + '"' + attrs + ' autocomplete="off" spellcheck="false" /></label>';
  }

  function authHtml() {
    const isReg = app.screen === 'REGISTER';
    const isAdmin = !isReg && auth.isAdmin;
    const badge = isReg ? 'NEW PASSENGER' : (isAdmin ? 'ADMIN ACCESS' : 'PASSENGER PORTAL');
    const badgeCls = isAdmin ? 'pill-gold' : 'pill-red';
    const title = isReg ? 'Create Metro Bus Account' : (isAdmin ? 'Administrator Sign In' : 'Passenger Sign In');
    const sub = isReg ? 'Register once to book seats and manage e-tickets.'
      : (isAdmin ? 'Authorized fleet and route management access.' : 'Access your bookings, seat maps, and e-tickets.');
    let fields = '';
    if (isReg) {
      fields += inputField('Full Name', 'auth.name', auth.name, 'e.g. Muhammad Rehan', { maxlength: 60 });
      fields += inputField('Username', 'auth.user', auth.user, 'Enter username', { maxlength: 20 });
      fields += inputField('Password', 'auth.pass', auth.pass, 'Minimum 3 characters', { type: 'password' });
      fields += '<div class="field-row">' +
        inputField('CNIC', 'auth.cnic', auth.cnic, '35202-1234567-1', { maxlength: 25, inputmode: 'numeric' }) +
        '<div class="radio-group"><span>Passenger Type</span><div class="radio-options">' +
          '<button type="button" class="radio-pill' + (auth.category === 'Standard' ? ' active' : '') + '" data-action="set-category" data-value="Standard"><span class="dot"></span>Standard</button>' +
          '<button type="button" class="radio-pill' + (auth.category === 'Student' ? ' active' : '') + '" data-action="set-category" data-value="Student"><span class="dot"></span>Student</button>' +
        '</div></div>' +
      '</div>' +
      '<p class="radio-note">Students get 20% off on every ticket.</p>';
    } else {
      fields += inputField('Username', 'auth.user', auth.user, auth.isAdmin ? 'admin' : 'Enter username', { maxlength: 20 });
      fields += inputField('Password', 'auth.pass', auth.pass, 'Minimum 3 characters', { type: 'password' });
    }
    let links = '';
    if (app.screen === 'LOGIN' && !auth.isAdmin) {
      links += '<button type="button" class="btn btn-secondary btn-block" data-action="open-register">Create Account</button>';
    }
    if (isReg) {
      links += '<button type="button" class="btn btn-secondary btn-block" data-action="open-login" data-admin="0">Back to Sign In</button>';
    }
    const hint = isAdmin ? 'Demo admin: admin / admin123'
      : (isReg ? 'All fields are required. CNIC must be 13 digits.' : 'Demo passenger: ali / ali123');
    return '<div class="auth-wrap"><section class="card auth-card">' +
      '<div class="stripe"></div>' +
      '<span class="pill ' + badgeCls + '">' + badge + '</span>' +
      '<h2 class="panel-title">' + title + '</h2>' +
      '<p class="muted small">' + sub + '</p>' +
      '<form class="auth-form" data-form="auth" novalidate>' + fields +
        '<button type="submit" class="btn btn-primary btn-lg btn-block">' + (isReg ? 'Create Account' : 'Sign In') + '</button>' +
      '</form>' +
      (links ? '<div class="auth-links">' + links + '</div>' : '') +
      '<div class="alert-slot centered">' + alertHtml() + '</div>' +
      '<p class="auth-hint">' + hint + '</p>' +
    '</section></div>';
  }

  // ---------- DASHBOARD ----------

  function dashboardHtml() {
    if (!app.cur) return '';
    const uid = app.cur.passengerId;
    let active = 0, total = 0;
    data.bookings.forEach(function (b) {
      if (b.passengerId === uid) { total++; if (b.status === 'Active') active++; }
    });
    return '<section class="card dash-banner"><div class="stripe"></div>' +
      '<div class="dash-banner-row">' +
        '<div>' +
          '<span class="pill pill-red">PASSENGER ID #' + uid + '</span>' +
          '<h2 style="margin-top:8px">Welcome, ' + esc(app.cur.name) + '</h2>' +
        '</div>' +
        '<div class="alert-slot">' + alertHtml() + '</div>' +
      '</div>' +
    '</section>' +
    '<div class="dash-stats">' +
      '<div class="card stat-card"><div class="stat-bar green"></div><div><div class="stat-label">ACTIVE TICKETS</div><div class="stat-value">' + active + '</div></div></div>' +
      '<div class="card stat-card"><div class="stat-bar gold"></div><div><div class="stat-label">TOTAL TRIPS</div><div class="stat-value">' + total + '</div></div></div>' +
    '</div>' +
    '<div class="dash-actions">' +
      '<div class="card action-card accent-top"><h3>Browse Routes &amp; Book</h3><p>View bus departures and reserve your seats.</p>' +
        '<button type="button" class="btn btn-primary" data-action="nav-routes">Open</button></div>' +
      '<div class="card action-card"><h3>My Bought Tickets</h3><p>View receipts or cancel active tickets (80% refund).</p>' +
        '<button type="button" class="btn btn-secondary" data-action="nav-tickets">Open</button></div>' +
    '</div>' +
    '<div class="center"><button type="button" class="btn btn-secondary btn-lg" style="min-width:280px" data-action="logout">Logout</button></div>';
  }

  // ---------- ROUTES ----------

  function routesHtml() {
    const rows = data.routes.map(function (r, i) {
      const free = freeCount(i);
      const cls = free === 0 ? 'free-red' : (free <= 10 ? 'free-amber' : 'free-green');
      return '<div class="card route-row">' +
        '<span class="pill pill-red">' + esc(r.busNo) + '</span>' +
        '<span class="route-name">' + esc(r.from) + ' &rarr; ' + esc(r.to) + '</span>' +
        '<span class="route-time">' + esc(r.time) + '</span>' +
        '<span class="pill pill-gold">Rs.' + esc(r.fare) + '</span>' +
        '<span class="free-count ' + cls + '">' + free + '/' + SEAT_CAP + ' Free</span>' +
        '<span class="route-go"><button type="button" class="btn btn-primary btn-sm" data-action="select-route" data-idx="' + i + '"' + (free > 0 ? '' : ' disabled') + '>' + (free > 0 ? 'Select Seats' : 'Full') + '</button></span>' +
      '</div>';
    }).join('');
    return '<div class="screen-head">' +
      '<div><h2 class="screen-title">Metro Bus Departures</h2><p class="muted">Choose a route to view seats and book.</p></div>' +
      '<div class="alert-slot">' + alertHtml() + '</div>' +
    '</div>' +
    '<div class="route-list">' + (rows || '<div class="card empty-card">No routes available. Ask an administrator to add one.</div>') + '</div>';
  }

  // ---------- SEAT MAP ----------

  function seatmapHtml() {
    const rIdx = mapState.routeIdx;
    const r = data.routes[rIdx];
    const gridSeats = data.seats[rIdx];
    if (!r || !gridSeats) return '';
    let grid = '<div class="seat-row head-row"><span></span><span>A</span><span>B</span><span class="aisle"></span><span>C</span><span>D</span></div>';
    for (let i = 0; i < ROWS; i++) {
      let cells = '';
      for (let j = 0; j < COLS; j++) {
        if (j === 2) cells += '<span class="aisle"></span>';
        const booked = gridSeats[i][j] === 'B';
        const selected = !!mapState.sel[i][j];
        let cls = 'seat';
        if (booked) cls += ' booked';
        if (selected && !booked) cls += ' selected';
        if (i < 2) cls += ' reserved';
        cells += '<button type="button" class="' + cls + '" data-action="seat" data-row="' + i + '" data-col="' + j + '"' +
          (booked ? ' aria-disabled="true"' : '') + '>' + COLS_LETTERS[j] + (i + 1) + '</button>';
      }
      grid += '<div class="seat-row' + (i < 2 ? ' reserved-row' : '') + '">' +
        '<span class="row-label' + (i < 2 ? ' pink' : '') + '">R' + (i + 1) + '</span>' + cells + '</div>';
    }
    const labels = selectedSeatLabels();
    const student = mapState.student;
    const total = calcFare(r.fare, mapState.selCount, student);
    return '<div class="seatmap-grid">' +
      '<section class="card cabin-card">' +
        '<div class="cabin-head"><h2>Select Seats</h2><span class="pink-note">Pink border: Women/Children (R1-R2)</span></div>' +
        '<div class="cabin-grid" role="group" aria-label="Seat map">' + grid + '</div>' +
      '</section>' +
      '<section class="card summary-card">' +
        '<h2 class="summary-title">' + esc(r.from) + ' &rarr; ' + esc(r.to) + '</h2>' +
        '<p class="summary-route-meta">' + esc(r.busNo) + ' &nbsp;|&nbsp; ' + esc(r.time) + ' &nbsp;|&nbsp; Rs.' + esc(r.fare) + '</p>' +
        '<p class="selected-line">Selected (' + mapState.selCount + '/4): ' + (labels ? esc(labels) : 'None') + '</p>' +
        '<button type="button" class="btn btn-secondary btn-block" data-action="toggle-wc">Women/Children (R1-R2): ' + (mapState.womanChild ? 'ON' : 'OFF') + '</button>' +
        '<p class="category-line' + (student ? ' green' : '') + '">' + (student ? 'Category: Student (20% off)' : 'Category: Standard') + '</p>' +
        '<div class="fare-box"><span>Total Fare</span><strong>Rs.' + Math.trunc(total) + '</strong></div>' +
        '<button type="button" class="btn btn-primary btn-lg btn-block" data-action="confirm-booking">Confirm Booking</button>' +
        '<div class="legend">' +
          '<span><i class="swatch free"></i>Free</span>' +
          '<span><i class="swatch booked"></i>Booked</span>' +
          '<span><i class="swatch selected"></i>Selected</span>' +
          '<span><i class="swatch wc"></i><span style="color:#e886ae">Women/Child</span></span>' +
        '</div>' +
        '<div class="alert-slot">' + alertHtml() + '</div>' +
      '</section>' +
    '</div>';
  }

  // ---------- TICKET ----------

  function ticketHtml() {
    if (app.actBkg < 0 || !data.bookings[app.actBkg]) return '';
    const b = data.bookings[app.actBkg];
    const r = data.routes.find(function (x) { return x.id === b.routeId; }) || { busNo: '-', from: 'Route #' + b.routeId, to: '', time: '-' };
    const u = findUserById(b.passengerId) || { name: 'Passenger #' + b.passengerId };
    const active = b.status === 'Active';
    const badges = String(b.seatLabels || '').split(',').filter(Boolean).map(function (s) {
      return '<span class="pill pill-red">' + esc(s) + '</span>';
    }).join('') || '<span class="muted">None</span>';
    return '<div class="ticket-wrap">' +
      '<section class="card ticket-card">' +
        '<div class="stripe"></div>' +
        '<div class="ticket-main">' +
          '<span class="pill pill-red">METRO BUS &nbsp;/&nbsp; BOARDING PASS</span>' +
          '<h2 class="ticket-no">Ticket #' + b.ticketNo + '</h2>' +
          '<div class="t-label">PASSENGER</div>' +
          '<div class="t-value">' + esc(u.name) + ' &nbsp;(ID #' + b.passengerId + ')</div>' +
          '<div class="t-label">CORRIDOR</div>' +
          '<div class="t-value">' + esc(r.from) + ' &rarr; ' + esc(r.to) + '</div>' +
          '<div class="t-label">RESERVED SEATS</div>' +
          '<div class="seat-badges">' + badges + '</div>' +
          '<div class="t-label">TOTAL FARE PAID</div>' +
          '<div class="t-fare">Rs.' + Math.trunc(b.totalFare) + '</div>' +
        '</div>' +
        '<div class="ticket-side">' +
          '<div class="t-label">BUS &amp; DEPARTURE</div>' +
          '<div class="t-value"><span class="pill pill-slate">' + esc(r.busNo) + '</span></div>' +
          '<div class="t-label">Departure Time</div>' +
          '<div class="t-value">' + esc(r.time) + '</div>' +
          '<div class="t-label">TICKET STATUS</div>' +
          '<div class="t-value"><span class="pill ' + (active ? 'pill-green' : 'pill-red') + '">' + (active ? 'ACTIVE' : 'CANCELLED') + '</span></div>' +
          '<p class="refund-note">Refund Policy: 80% before departure</p>' +
          '<div class="t-label">Booking Date</div>' +
          '<div class="t-value">' + esc(b.date || 'N/A') + '</div>' +
        '</div>' +
      '</section>' +
      '<div class="ticket-actions">' +
        '<button type="button" class="btn btn-secondary" data-action="cancel-ticket"' + (active ? '' : ' disabled') + '>Cancel Ticket (80% Refund)</button>' +
        '<button type="button" class="btn btn-primary" data-action="book-another">Book Another Seat</button>' +
        '<button type="button" class="btn btn-secondary" data-action="go-my-tickets">My Tickets</button>' +
      '</div>' +
      '<div class="alert-slot centered">' + alertHtml() + '</div>' +
    '</div>';
  }

  // ---------- MY TICKETS ----------

  function myTicketsHtml() {
    if (!app.cur) return '';
    const uid = app.cur.passengerId;
    const q = historyState.searchQuery;
    const filtered = filteredOwnBookings(q);
    const total = filtered.length;
    const maxScroll = Math.max(0, total - 5);
    if (historyState.scroll > maxScroll) historyState.scroll = maxScroll;
    if (historyState.scroll < 0) historyState.scroll = 0;
    const rows = filtered.slice(historyState.scroll, historyState.scroll + 5).map(function (idx) {
      const b = data.bookings[idx];
      const r = data.routes.find(function (x) { return x.id === b.routeId; });
      const routeStr = r ? (r.from + ' \u2192 ' + r.to) : ('Route #' + b.routeId);
      const active = b.status === 'Active';
      return '<div class="ticket-row">' +
        '<div class="tr-col"><strong>#' + b.ticketNo + '</strong><span class="muted small">' + esc(r ? r.busNo : '-') + '</span></div>' +
        '<div class="tr-col tr-route"><strong>' + esc(routeStr) + '</strong><span class="muted small">Seats: ' + esc(b.seatLabels || '-') + '</span></div>' +
        '<div class="tr-fare">Rs.' + Math.trunc(b.totalFare) + '</div>' +
        '<div class="tr-status"><span class="pill ' + (active ? 'pill-green' : 'pill-red') + '">' + (active ? 'ACTIVE' : 'CANCELLED') + '</span></div>' +
        '<div class="tr-actions">' +
          '<button type="button" class="btn btn-secondary btn-sm" data-action="view-receipt" data-idx="' + idx + '">View Receipt</button>' +
          '<button type="button" class="btn btn-primary btn-sm" data-action="cancel-own-ticket" data-idx="' + idx + '"' + (active ? '' : ' disabled') + '>Cancel (80% Refund)</button>' +
        '</div>' +
      '</div>';
    }).join('');
    const emptyMsg = q === '' ? 'No tickets found for your account yet. Browse routes to book.' : 'No matching booking found.';
    return '<div class="screen-head">' +
      '<div><h2 class="screen-title">My Bought Tickets</h2><p class="muted">Showing ' + total + ' booking(s) for Passenger #' + uid + '</p></div>' +
      '<div class="head-tools">' +
        '<div class="alert-slot">' + alertHtml() + '</div>' +
        '<div class="pager">' +
          '<button type="button" class="btn btn-secondary btn-sm" data-action="my-prev"' + (historyState.scroll > 0 ? '' : ' disabled') + '>Prev</button>' +
          '<button type="button" class="btn btn-secondary btn-sm" data-action="my-next"' + (historyState.scroll < maxScroll ? '' : ' disabled') + '>Next</button>' +
        '</div>' +
      '</div>' +
    '</div>' +
    '<section class="card list-card">' +
      '<div class="search-row">' +
        '<label class="field inline-field"><span>Search by Name / Ticket #</span>' +
          '<input type="text" data-bind="history.searchQuery" data-live="1" value="' + esc(q) + '" placeholder="e.g. Ali or 5001" autocomplete="off" spellcheck="false" /></label>' +
        '<button type="button" class="btn btn-secondary" data-action="clear-search"' + (q ? '' : ' disabled') + '>Clear</button>' +
      '</div>' +
      '<div class="ticket-list">' + (rows || '<div class="empty-msg">' + emptyMsg + '</div>') + '</div>' +
    '</section>';
  }

  // ---------- ADMIN ----------

  function adminBookingsHtml() {
    const total = data.bookings.length;
    const maxScroll = Math.max(0, total - 6);
    const offset = Math.min(Math.max(0, admin.listOffset), maxScroll);
    admin.listOffset = offset;
    const rows = data.bookings.slice(offset, offset + 6).map(function (b) {
      const u = findUserById(b.passengerId);
      const r = data.routes.find(function (x) { return x.id === b.routeId; });
      const act = b.status === 'Active';
      return '<tr>' +
        '<td class="nowrap">#' + b.ticketNo + '</td>' +
        '<td>' + esc(u ? u.name : 'ID #' + b.passengerId) + '</td>' +
        '<td>' + esc(r ? r.from + ' \u2192 ' + r.to : '-') + '</td>' +
        '<td>' + esc(b.seatLabels) + '</td>' +
        '<td class="fare-cell">Rs.' + Math.trunc(b.totalFare) + '</td>' +
        '<td><span class="pill ' + (act ? 'pill-green' : 'pill-red') + '">' + (act ? 'ACTIVE' : 'CANCELLED') + '</span></td>' +
      '</tr>';
    }).join('');
    return '<section class="card list-card">' +
      (total === 0 ? '<div class="empty-msg">No bookings yet.</div>' :
        '<div class="table-wrap"><table class="data-table"><thead><tr><th>TICKET</th><th>PASSENGER</th><th>CORRIDOR</th><th>SEATS</th><th>FARE</th><th>STATUS</th></tr></thead><tbody>' + rows + '</tbody></table></div>') +
      '<div class="admin-pager">' +
        '<button type="button" class="btn btn-secondary btn-sm" data-action="admin-prev"' + (offset > 0 ? '' : ' disabled') + '>Prev</button>' +
        '<button type="button" class="btn btn-secondary btn-sm" data-action="admin-next"' + (offset < maxScroll ? '' : ' disabled') + '>Next</button>' +
      '</div>' +
    '</section>';
  }

  function adminSearchHtml() {
    const results = searchPassengerList(admin.searchQuery);
    const total = results.length;
    const maxScroll = Math.max(0, total - 6);
    const offset = Math.min(Math.max(0, admin.listOffset), maxScroll);
    admin.listOffset = offset;
    const rows = results.slice(offset, offset + 6).map(function (u) {
      return '<tr>' +
        '<td><span style="color:var(--gold);font-weight:700">#' + u.passengerId + '</span> &nbsp;' + esc(u.name) + '</td>' +
        '<td class="nowrap">' + esc(u.cnic) + '</td>' +
        '<td><span class="pill ' + (u.category === 'Student' ? 'pill-gold' : 'pill-slate') + '">' + esc(u.category) + '</span></td>' +
        '<td>' + esc(u.username) + '</td>' +
      '</tr>';
    }).join('');
    const empty = admin.searchQuery === '' ? 'No registered passengers found.'
      : 'No passenger name contains "' + esc(admin.searchQuery) + '".';
    return '<section class="card list-card">' +
      '<div class="search-row">' +
        '<label class="field inline-field"><span>Search Passenger by Name:</span>' +
          '<input type="text" data-bind="admin.searchQuery" data-live="1" value="' + esc(admin.searchQuery) + '" placeholder="e.g. Rehan" autocomplete="off" spellcheck="false" /></label>' +
        '<span class="pill pill-slate">' + total + ' ' + (total === 1 ? 'MATCH' : 'MATCHES') + '</span>' +
      '</div>' +
      (total === 0 ? '<div class="empty-msg">' + empty + '</div>' :
        '<div class="table-wrap"><table class="data-table"><thead><tr><th>PASSENGER</th><th>CNIC</th><th>CATEGORY</th><th>USERNAME</th></tr></thead><tbody>' + rows + '</tbody></table></div>') +
      '<div class="admin-pager">' +
        '<button type="button" class="btn btn-secondary btn-sm" data-action="admin-prev"' + (offset > 0 ? '' : ' disabled') + '>Prev</button>' +
        '<button type="button" class="btn btn-secondary btn-sm" data-action="admin-next"' + (offset < maxScroll ? '' : ' disabled') + '>Next</button>' +
      '</div>' +
    '</section>';
  }

  function adminRoutesHtml() {
    const total = data.routes.length;
    const maxScroll = Math.max(0, total - 6);
    const offset = Math.min(Math.max(0, admin.listOffset), maxScroll);
    admin.listOffset = offset;
    const routeButtons = data.routes.slice(offset, offset + 6).map(function (r, k) {
      const idx = offset + k;
      let bkgs = 0;
      data.bookings.forEach(function (b) { if (b.routeId === r.id && b.status === 'Active') bkgs++; });
      return '<button type="button" class="btn route-edit-btn ' + (idx === admin.routeIdx ? 'btn-primary' : 'btn-secondary') + '" data-action="admin-route-select" data-idx="' + idx + '">' +
        esc(r.busNo) + ' &nbsp; ' + esc(r.from) + ' &rarr; ' + esc(r.to) + ' &nbsp; (' + bkgs + ' bkgs, Rs.' + esc(r.fare) + ')</button>';
    }).join('');
    let formHtml;
    if (admin.subForm === 0) {
      formHtml = '<label class="field"><span>Fare (Rs.)</span>' +
          '<input type="text" inputmode="numeric" data-bind="admin.fareStr" value="' + esc(admin.fareStr) + '" placeholder="e.g. 50" autocomplete="off" /></label>' +
        '<label class="field mt"><span>Departure Time</span>' +
          '<input type="text" data-bind="admin.timeStr" value="' + esc(admin.timeStr) + '" placeholder="e.g. 08:00 AM" autocomplete="off" /></label>' +
        '<button type="button" class="btn btn-primary btn-block mt" data-action="admin-save-route"' + (total > 0 ? '' : ' disabled') + '>Save Route Changes</button>';
    } else {
      const spec = [
        ['Bus No', 'admin.busNo', admin.busNo, 'Bus No'],
        ['Origin', 'admin.from', admin.from, 'Origin'],
        ['Destination', 'admin.to', admin.to, 'Destination'],
        ['Time', 'admin.newTime', admin.newTime, 'Time'],
        ['Fare', 'admin.newFare', admin.newFare, 'Fare']
      ];
      formHtml = spec.map(function (f, k) {
        return '<label class="field' + (k > 0 ? ' mt' : '') + '"><span>' + f[0] + '</span>' +
          '<input type="text" data-bind="' + f[1] + '" value="' + esc(f[2]) + '" placeholder="' + f[3] + '" autocomplete="off" /></label>';
      }).join('') +
        '<button type="button" class="btn btn-primary btn-block mt" data-action="admin-add-route">Add New Route</button>';
    }
    return '<div class="admin-grid">' +
      '<section class="card admin-panel">' +
        '<h3>Fleet Routes (Click to Edit)</h3>' +
        '<div class="route-btn-list">' + (routeButtons || '<p class="muted small">No routes available. Add a new route to get started.</p>') + '</div>' +
        '<div class="admin-pager">' +
          '<button type="button" class="btn btn-secondary btn-sm" data-action="admin-prev"' + (offset > 0 ? '' : ' disabled') + '>Prev</button>' +
          '<button type="button" class="btn btn-secondary btn-sm" data-action="admin-next"' + (offset < maxScroll ? '' : ' disabled') + '>Next</button>' +
        '</div>' +
      '</section>' +
      '<section class="card admin-panel">' +
        '<div class="sub-tabs">' +
          '<button type="button" class="btn ' + (admin.subForm === 0 ? 'btn-primary' : 'btn-secondary') + '" data-action="admin-subform" data-sub="0">Edit Selected</button>' +
          '<button type="button" class="btn ' + (admin.subForm === 1 ? 'btn-primary' : 'btn-secondary') + '" data-action="admin-subform" data-sub="1">Add New Route</button>' +
        '</div>' +
        formHtml +
      '</section>' +
    '</div>';
  }

  function adminHtml() {
    let rev = 0, activeB = 0;
    data.bookings.forEach(function (b) {
      rev += b.status === 'Active' ? b.totalFare : b.totalFare * 0.20;
      if (b.status === 'Active') activeB++;
    });
    const tabs = ['Manage Routes', 'All Bookings', 'Search Passengers'].map(function (t, i) {
      return '<button type="button" class="btn ' + (admin.tab === i ? 'btn-primary' : 'btn-secondary') + '" data-action="admin-tab" data-tab="' + i + '">' + t + '</button>';
    }).join('');
    let body;
    if (admin.tab === 1) body = adminBookingsHtml();
    else if (admin.tab === 2) body = adminSearchHtml();
    else body = adminRoutesHtml();
    return '<div class="kpi-grid">' +
        '<div class="card kpi"><div class="stat-bar green"></div><div><div class="stat-label">TOTAL REVENUE (NET)</div><div class="stat-value">Rs.' + Math.trunc(rev) + '</div></div></div>' +
        '<div class="card kpi"><div class="stat-bar gold"></div><div><div class="stat-label">ACTIVE BOOKINGS</div><div class="stat-value">' + activeB + '</div></div></div>' +
        '<div class="card kpi"><div class="stat-bar red"></div><div><div class="stat-label">ACTIVE ROUTES</div><div class="stat-value">' + data.routes.length + '</div></div></div>' +
      '</div>' +
      '<div class="admin-tabs">' + tabs + '<div class="alert-slot">' + alertHtml() + '</div></div>' +
      body;
  }

  function screenHtml() {
    switch (app.screen) {
      case 'LOGIN':
      case 'REGISTER': return authHtml();
      case 'DASHBOARD': return dashboardHtml();
      case 'ROUTES': return routesHtml();
      case 'SEATMAP': return seatmapHtml();
      case 'TICKET': return ticketHtml();
      case 'MY_TICKETS': return myTicketsHtml();
      case 'ADMIN': return adminHtml();
      default: return mainHtml();
    }
  }

  function render() {
    root.innerHTML = headerHtml() + '<main class="container">' + screenHtml() + footerHtml() + '</main>';
    saveSessionState();
    if (app.focusBind) {
      const sel = '[data-bind="' + app.focusBind + '"]';
      const target = root.querySelector(sel);
      app.focusBind = null;
      if (target) {
        target.focus();
        try { target.setSelectionRange(target.value.length, target.value.length); } catch (e) { /* ignore */ }
      }
    }
  }

  function renderWithFocus(bind) {
    app.focusBind = bind;
    render();
  }

  // ---------- actions: auth ----------

  function openLogin(isAdmin) {
    auth = { field: 1, name: '', user: '', pass: '', cnic: '', category: 'Standard', isAdmin: !!isAdmin };
    app.screen = 'LOGIN';
    app.msg = isAdmin ? 'Enter administrator credentials.' : 'Enter your passenger credentials.';
    app.msgError = false;
    render();
  }

  function openRegister() {
    auth = { field: 0, name: '', user: '', pass: '', cnic: '', category: 'Standard', isAdmin: false };
    app.screen = 'REGISTER';
    app.msg = 'Complete passenger registration.';
    app.msgError = false;
    render();
  }

  function submitRegister() {
    if (!auth.name || !auth.user || !auth.pass || !auth.cnic || !auth.category) {
      app.msg = 'Please complete all registration fields.';
      app.msgError = true;
      render();
      return;
    }
    if (!/^[A-Za-z ]+$/.test(auth.name) || !/[A-Za-z]/.test(auth.name)) {
      app.msg = 'Name must contain letters and spaces only.';
      app.msgError = true;
      render();
      return;
    }
    if (auth.user.length < 3 || auth.user.length > 20 || /\s/.test(auth.user)) {
      app.msg = 'Username must be 3-20 chars with no spaces.';
      app.msgError = true;
      render();
      return;
    }
    if (auth.pass.length < 3) {
      app.msg = 'Password must be at least 3 characters.';
      app.msgError = true;
      render();
      return;
    }
    const cleanCnic = auth.cnic.replace(/-/g, '');
    if (!/^\d{13}$/.test(cleanCnic)) {
      app.msg = 'CNIC must be exactly 13 digits.';
      app.msgError = true;
      render();
      return;
    }
    if (data.users.length >= MAX_USERS) {
      app.msg = 'Passenger registry capacity reached.';
      app.msgError = true;
      render();
      return;
    }
    if (data.users.some(function (u) { return u.username === auth.user; })) {
      app.msg = 'That username is already registered.';
      app.msgError = true;
      render();
      return;
    }
    let nextId = 1001;
    data.users.forEach(function (u) { if (u.passengerId >= nextId) nextId = u.passengerId + 1; });
    data.users.push({
      passengerId: nextId, name: auth.name, username: auth.user,
      password: simpleHash(auth.pass), cnic: cleanCnic, category: auth.category
    });
    saveData();
    auth = { field: 1, name: '', user: '', pass: '', cnic: '', category: 'Standard', isAdmin: false };
    app.screen = 'LOGIN';
    app.msg = 'Account created (ID #' + nextId + '). Please log in.';
    app.msgError = false;
    render();
  }

  function submitLogin() {
    if (!auth.user || !auth.pass) {
      app.msg = 'Enter both username and password.';
      app.msgError = true;
      render();
      return;
    }
    if (auth.isAdmin) {
      if (auth.user === 'admin' && auth.pass === 'admin123') {
        auth.user = '';
        auth.pass = '';
        app.cur = null;
        app.screen = 'ADMIN';
        app.msg = 'Administrator session started.';
        app.msgError = false;
        admin.tab = 0;
        admin.subForm = 0;
        admin.listOffset = 0;
        admin.searchQuery = '';
        admin.searchFocus = false;
        if (data.routes.length > 0 && !admin.fareStr) {
          admin.routeIdx = 0;
          admin.fareStr = String(data.routes[0].fare);
          admin.timeStr = data.routes[0].time;
        }
        render();
      } else {
        app.msg = 'Invalid admin credentials.';
        app.msgError = true;
        render();
      }
      return;
    }
    const hashed = simpleHash(auth.pass);
    const legacy = encodePass(auth.pass);
    const user = data.users.find(function (u) {
      return u.username === auth.user && (u.password === hashed || u.password === legacy);
    });
    if (!user) {
      app.msg = 'Incorrect username or password.';
      app.msgError = true;
      render();
      return;
    }
    if (user.password !== hashed) {
      user.password = hashed; // upgrade legacy records on first login
      saveData();
    }
    app.cur = user;
    app.actBkg = -1;
    auth = { field: 1, name: '', user: '', pass: '', cnic: '', category: 'Standard', isAdmin: false };
    app.screen = 'DASHBOARD';
    app.msg = 'Welcome back, ' + user.name + '.';
    app.msgError = false;
    render();
  }

  function submitAuth() {
    if (app.screen === 'REGISTER') submitRegister();
    else if (app.screen === 'LOGIN') submitLogin();
  }

  // ---------- actions: navigation ----------

  function handleBack() {
    switch (app.screen) {
      case 'SEATMAP':
        app.screen = 'ROUTES';
        break;
      case 'TICKET':
        app.screen = app.ticketReturn;
        break;
      case 'MY_TICKETS':
      case 'ROUTES':
        app.screen = 'DASHBOARD';
        break;
      default:
        app.screen = 'MAIN';
        app.cur = null;
        break;
    }
    app.msg = 'Returned to previous screen.';
    app.msgError = false;
    mapState.isError = false;
    historyState.isError = false;
    admin.isError = false;
    render();
  }

  function logout() {
    app.cur = null;
    app.actBkg = -1;
    app.screen = 'MAIN';
    app.msg = 'Signed out safely.';
    app.msgError = false;
    render();
  }

  function goMyTickets() {
    historyState.scroll = 0;
    historyState.isError = false;
    historyState.searchQuery = '';
    historyState.searchFocus = true;
    app.screen = 'MY_TICKETS';
    app.msg = 'Viewing your bought tickets.';
    app.msgError = false;
    app.focusBind = 'history.searchQuery';
    render();
  }

  // ---------- actions: bookings ----------

  function selectRoute(idx) {
    const r = data.routes[idx];
    if (!r || freeCount(idx) <= 0) return;
    mapState.routeIdx = idx;
    mapState.sel = emptySelection();
    mapState.selCount = 0;
    mapState.womanChild = false;
    mapState.isError = false;
    mapState.student = !!(app.cur && app.cur.category === 'Student');
    app.screen = 'SEATMAP';
    app.msg = 'Select up to 4 seats. Rows 1-2 require Women/Children access.';
    app.msgError = false;
    render();
  }

  function toggleWomenChildren() {
    mapState.womanChild = !mapState.womanChild;
    if (!mapState.womanChild) {
      for (let r = 0; r < 2; r++) {
        for (let c = 0; c < COLS; c++) {
          if (mapState.sel[r][c]) {
            mapState.sel[r][c] = false;
            mapState.selCount--;
          }
        }
      }
    }
    mapState.isError = false;
    app.msg = mapState.womanChild ? 'Women/Children rows (1-2) unlocked.' : 'Women/Children rows (1-2) locked.';
    app.msgError = false;
    render();
  }

  function clickSeat(row, col) {
    const grid = data.seats[mapState.routeIdx];
    if (!grid || row < 0 || row >= ROWS || col < 0 || col >= COLS) return;
    if (grid[row][col] === 'B') {
      app.msg = 'Seat already booked. Pick an emerald seat.';
      app.msgError = true;
    } else if (row < 2 && !mapState.womanChild) {
      app.msg = 'Rows 1-2 are reserved for Women/Children.';
      app.msgError = true;
    } else if (mapState.sel[row][col]) {
      mapState.sel[row][col] = false;
      mapState.selCount--;
      app.msg = 'Seat deselected.';
      app.msgError = false;
    } else if (mapState.selCount >= 4) {
      app.msg = 'Maximum 4 seats allowed per booking.';
      app.msgError = true;
    } else {
      mapState.sel[row][col] = true;
      mapState.selCount++;
      app.msg = 'Seat added to your reservation.';
      app.msgError = false;
    }
    render();
  }

  function confirmBooking() {
    const rIdx = mapState.routeIdx;
    const r = data.routes[rIdx];
    if (!r) return;
    if (mapState.selCount < 1) {
      app.msg = 'Please select at least 1 seat before confirming.';
      app.msgError = true;
      render();
      return;
    }
    if (data.bookings.length >= BOOKING_CAP) {
      app.msg = 'Booking capacity reached. Cannot confirm.';
      app.msgError = true;
      render();
      return;
    }
    if (!app.cur) {
      app.msg = 'Please sign in again.';
      app.msgError = true;
      render();
      return;
    }
    const labels = selectedSeatLabels();
    const totalFare = calcFare(r.fare, mapState.selCount, mapState.student);
    const grid = data.seats[rIdx];
    for (let i = 0; i < ROWS; i++) {
      for (let j = 0; j < COLS; j++) {
        if (mapState.sel[i][j]) grid[i][j] = 'B';
      }
    }
    data.bookings.push({
      ticketNo: nextTicketNo(), passengerId: app.cur.passengerId, routeId: r.id,
      seatCount: mapState.selCount, seatLabels: labels, totalFare: totalFare,
      status: 'Active', date: todayStr()
    });
    app.actBkg = data.bookings.length - 1;
    app.ticketReturn = 'SEATMAP';
    saveData();
    mapState.sel = emptySelection();
    mapState.selCount = 0;
    mapState.isError = false;
    app.screen = 'TICKET';
    app.msg = 'Booking confirmed and e-ticket issued.';
    app.msgError = false;
    render();
  }

  function freeSeatsForBooking(b) {
    const rIdx = data.routes.findIndex(function (r) { return r.id === b.routeId; });
    if (rIdx < 0 || !data.seats[rIdx]) return;
    String(b.seatLabels || '').split(',').forEach(function (code) {
      if (code.length < 2) return;
      const col = code.charCodeAt(0) - 65;
      const rowNum = parseInt(code.slice(1), 10);
      if (!Number.isFinite(rowNum)) return;
      const row = rowNum - 1;
      if (row >= 0 && row < ROWS && col >= 0 && col < COLS) data.seats[rIdx][row][col] = 'F';
    });
  }

  function cancelBooking(idx) {
    const b = data.bookings[idx];
    if (!b || b.status !== 'Active') return null;
    b.status = 'Cancelled';
    freeSeatsForBooking(b);
    saveData();
    return b;
  }

  function cancelFromTicket() {
    const b = cancelBooking(app.actBkg);
    if (!b) return;
    app.msg = 'Ticket cancelled. 80% Refund: ' + formatRefund(b.totalFare);
    app.msgError = false;
    render();
  }

  function cancelFromMyTickets(idx) {
    const b = cancelBooking(idx);
    if (!b) return;
    historyState.isError = false;
    app.msg = 'Ticket #' + b.ticketNo + ' cancelled. 80% refund: ' + formatRefund(b.totalFare);
    app.msgError = false;
    render();
  }

  // ---------- actions: admin ----------

  function selectAdminRoute(idx) {
    const r = data.routes[idx];
    if (!r) return;
    admin.routeIdx = idx;
    admin.fareStr = String(r.fare);
    admin.timeStr = r.time;
    admin.subForm = 0;
    admin.field = 0;
    admin.isError = false;
    app.msg = 'Selected ' + r.busNo + ' for editing.';
    app.msgError = false;
    render();
  }

  function saveAdminRoute() {
    const r = data.routes[admin.routeIdx];
    if (!r) {
      app.msg = 'Select a route to edit first.';
      app.msgError = true;
      render();
      return;
    }
    const fare = isValidGoodFare(admin.fareStr);
    if (fare === null) {
      app.msg = 'Fare must be digits only and greater than 0.';
      app.msgError = true;
      admin.isError = true;
      render();
      return;
    }
    if (!isValidDepartureTime(admin.timeStr)) {
      app.msg = 'Time must match HH:MM or HH:MM AM/PM.';
      app.msgError = true;
      admin.isError = true;
      render();
      return;
    }
    r.fare = fare;
    r.time = admin.timeStr;
    saveData();
    admin.isError = false;
    app.msg = 'Updated ' + r.busNo + ' schedule and fare.';
    app.msgError = false;
    render();
  }

  function addAdminRoute() {
    if (data.routes.length >= MAX_ROUTES) {
      app.msg = 'Maximum 10 routes reached.';
      app.msgError = true;
      admin.isError = true;
      render();
      return;
    }
    if (!admin.busNo || !admin.from || !admin.to || !admin.newTime || !admin.newFare) {
      app.msg = 'Complete all 5 fields with a positive fare.';
      app.msgError = true;
      admin.isError = true;
      render();
      return;
    }
    if (!isValidDepartureTime(admin.newTime)) {
      app.msg = 'Time must match HH:MM or HH:MM AM/PM.';
      app.msgError = true;
      admin.isError = true;
      render();
      return;
    }
    const fare = isValidGoodFare(admin.newFare);
    if (fare === null) {
      app.msg = 'Fare must be digits only and greater than 0.';
      app.msgError = true;
      admin.isError = true;
      render();
      return;
    }
    let nextId = 1;
    data.routes.forEach(function (r) { if (r.id >= nextId) nextId = r.id + 1; });
    const idx = data.routes.length;
    data.routes.push({ id: nextId, from: admin.from, to: admin.to, time: admin.newTime, busNo: admin.busNo, seats: SEAT_CAP, fare: fare });
    for (let i = 0; i < ROWS; i++) for (let j = 0; j < COLS; j++) data.seats[idx][i][j] = 'F';
    saveData();
    admin.busNo = '';
    admin.from = '';
    admin.to = '';
    admin.newTime = '';
    admin.newFare = '';
    admin.field = 0;
    admin.isError = false;
    admin.listOffset = Math.max(0, data.routes.length - 6);
    app.msg = 'New route added with 40 free seats.';
    app.msgError = false;
    render();
  }

  function adminItemCount() {
    if (admin.tab === 1) return data.bookings.length;
    if (admin.tab === 2) return searchPassengerList(admin.searchQuery).length;
    return data.routes.length;
  }

  function adminPage(delta) {
    const maxScroll = Math.max(0, adminItemCount() - 6);
    admin.listOffset = Math.min(Math.max(0, admin.listOffset + delta), maxScroll);
    render();
  }

  // ---------- event wiring ----------

  root.addEventListener('submit', function (e) {
    const form = e.target.closest('form[data-form]');
    if (!form) return;
    e.preventDefault();
    if (form.dataset.form === 'auth') submitAuth();
  });

  root.addEventListener('input', function (e) {
    const el = e.target.closest('[data-bind]');
    if (!el) return;
    const bind = el.dataset.bind;
    const dot = bind.indexOf('.');
    const scope = bind.slice(0, dot);
    const key = bind.slice(dot + 1);
    if (scope === 'auth') {
      auth[key] = el.value;
      return;
    }
    if (scope === 'admin') {
      admin[key] = el.value;
      if (key === 'searchQuery') {
        admin.listOffset = 0;
        const count = searchPassengerList(admin.searchQuery).length;
        app.msgError = false;
        admin.isError = false;
        app.msg = count === 0 ? 'No passenger names match your search.' : 'Found ' + count + ' matching passenger(s).';
        renderWithFocus(bind);
      }
      return;
    }
    if (scope === 'history') {
      historyState[key] = el.value;
      if (key === 'searchQuery') {
        historyState.scroll = 0;
        const matches = filteredOwnBookings(historyState.searchQuery).length;
        const err = matches === 0 && historyState.searchQuery !== '';
        historyState.isError = err;
        app.msgError = err;
        app.msg = err ? 'No matching booking found.' : 'Showing ' + matches + ' matching booking(s).';
        renderWithFocus(bind);
      }
    }
  });

  root.addEventListener('click', function (e) {
    const el = e.target.closest('[data-action]');
    if (!el || el.disabled) return;
    const action = el.dataset.action;
    switch (action) {
      case 'open-login':
        openLogin(el.dataset.admin === '1');
        break;
      case 'open-register':
        openRegister();
        break;
      case 'set-category':
        auth.category = el.dataset.value;
        render();
        break;
      case 'exit':
        app.msg = 'Session ended. You can close this tab.';
        app.msgError = false;
        render();
        break;
      case 'back':
        handleBack();
        break;
      case 'logout':
        logout();
        break;
      case 'nav-routes':
        historyState.isError = false;
        app.screen = 'ROUTES';
        app.msg = 'Choose a bus departure.';
        app.msgError = false;
        render();
        break;
      case 'nav-tickets':
        goMyTickets();
        break;
      case 'select-route':
        selectRoute(parseInt(el.dataset.idx, 10));
        break;
      case 'toggle-wc':
        toggleWomenChildren();
        break;
      case 'seat':
        clickSeat(parseInt(el.dataset.row, 10), parseInt(el.dataset.col, 10));
        break;
      case 'confirm-booking':
        confirmBooking();
        break;
      case 'cancel-ticket':
        cancelFromTicket();
        break;
      case 'book-another':
        app.screen = 'ROUTES';
        app.msg = 'Select a route for your next seat.';
        app.msgError = false;
        render();
        break;
      case 'go-my-tickets':
        goMyTickets();
        break;
      case 'view-receipt': {
        const idx = parseInt(el.dataset.idx, 10);
        const b = data.bookings[idx];
        if (!b) break;
        app.actBkg = idx;
        app.ticketReturn = 'MY_TICKETS';
        app.screen = 'TICKET';
        app.msg = 'Viewing e-ticket #' + b.ticketNo + '.';
        app.msgError = false;
        render();
        break;
      }
      case 'cancel-own-ticket':
        cancelFromMyTickets(parseInt(el.dataset.idx, 10));
        break;
      case 'clear-search':
        historyState.searchQuery = '';
        historyState.scroll = 0;
        historyState.isError = false;
        historyState.searchFocus = true;
        app.msg = 'Search cleared.';
        app.msgError = false;
        app.focusBind = 'history.searchQuery';
        render();
        break;
      case 'my-prev': {
        const maxScroll = Math.max(0, filteredOwnBookings(historyState.searchQuery).length - 5);
        historyState.scroll = Math.min(Math.max(0, historyState.scroll - 1), maxScroll);
        render();
        break;
      }
      case 'my-next': {
        const maxScroll = Math.max(0, filteredOwnBookings(historyState.searchQuery).length - 5);
        historyState.scroll = Math.min(Math.max(0, historyState.scroll + 1), maxScroll);
        render();
        break;
      }
      case 'admin-tab': {
        const tab = parseInt(el.dataset.tab, 10);
        admin.tab = tab;
        admin.listOffset = 0;
        admin.searchFocus = false;
        if (tab === 2) {
          admin.searchFocus = true;
          admin.isError = false;
          app.msg = 'Type a passenger name to search.';
          app.msgError = false;
          app.focusBind = 'admin.searchQuery';
        }
        render();
        break;
      }
      case 'admin-subform':
        admin.subForm = parseInt(el.dataset.sub, 10);
        admin.field = 0;
        render();
        break;
      case 'admin-route-select':
        selectAdminRoute(parseInt(el.dataset.idx, 10));
        break;
      case 'admin-save-route':
        saveAdminRoute();
        break;
      case 'admin-add-route':
        addAdminRoute();
        break;
      case 'admin-prev':
        adminPage(-1);
        break;
      case 'admin-next':
        adminPage(1);
        break;
      case 'reset-demo': {
        if (window.confirm('Reset all demo data (accounts, routes, seats and bookings) to the original sample?')) {
          try {
            localStorage.removeItem(STORAGE_KEY);
            localStorage.removeItem(SESSION_KEY);
          } catch (err) { /* ignore */ }
          window.location.reload();
        }
        break;
      }
      default:
        break;
    }
  });

  restoreSession();
  render();
})();
