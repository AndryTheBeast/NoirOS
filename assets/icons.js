/*
 * KindleOS icon set — line icons on a 24×24 grid, drawn with currentColor so
 * they follow the theme. Strokes are a little heavier than usual (2.1) so
 * they stay crisp on E-Ink.
 *
 * KOS.icon('clock')            → SVG markup string
 * KOS.icon('clock', 'big')     → with an extra class
 * KOS.icon('pet')              → the Companion's: the animal that was chosen, its egg, or a paw (KOS.face)
 */
(function (KOS) {
  'use strict';

  var I = {
    home: '<path d="M3 11l9-7 9 7"/><path d="M5 10v10h5v-6h4v6h5V10"/>',
    back: '<path d="M15 5l-7 7 7 7"/>',
    forward: '<path d="M9 5l7 7-7 7"/>',
    close: '<path d="M6 6l12 12M18 6L6 18"/>',
    percent: '<circle cx="7.5" cy="7.5" r="3"/><circle cx="16.5" cy="16.5" r="3"/><path d="M18.5 5.5l-13 13"/>',
    plus: '<path d="M12 5v14M5 12h14"/>',
    dice: '<rect x="3.5" y="3.5" width="17" height="17" rx="3"/><path d="M8.3 8.3h.01M15.7 8.3h.01M12 12h.01M8.3 15.7h.01M15.7 15.7h.01"/>',
    minus: '<path d="M5 12h14"/>',
    check: '<path d="M5 12.5l4.5 4.5L19 7"/>',
    chevron: '<path d="M9 6l6 6-6 6"/>',
    down: '<path d="M6 9l6 6 6-6"/>',
    up: '<path d="M6 15l6-6 6 6"/>',
    search: '<circle cx="11" cy="11" r="6.5"/><path d="M16 16l4.5 4.5"/>',
    more: '<circle cx="5" cy="12" r="1.3" class="f"/><circle cx="12" cy="12" r="1.3" class="f"/><circle cx="19" cy="12" r="1.3" class="f"/>',
    menu: '<path d="M4 7h16M4 12h16M4 17h16"/>',
    settings: '<circle cx="12" cy="12" r="3"/><path d="M12 2.5v3M12 18.5v3M2.5 12h3M18.5 12h3M5.3 5.3l2.1 2.1M16.6 16.6l2.1 2.1M5.3 18.7l2.1-2.1M16.6 7.4l2.1-2.1"/><circle cx="12" cy="12" r="6.5"/>',
    sliders: '<path d="M4 7h10M18 7h2M4 17h4M12 17h8"/><circle cx="16" cy="7" r="2"/><circle cx="10" cy="17" r="2"/>',
    clock: '<circle cx="12" cy="12" r="8.5"/><path d="M12 7v5l3.5 2"/>',
    alarm: '<circle cx="12" cy="13" r="7.5"/><path d="M12 9v4l2.5 1.5M4 5l3-2.5M20 5l-3-2.5"/>',
    timer: '<circle cx="12" cy="13.5" r="7.5"/><path d="M12 13.5V10M9.5 2.5h5M18.5 6.5l1.5-1.5"/>',
    place: '<path d="M12 20.5s-6.5-6-6.5-10.8a6.5 6.5 0 0 1 13 0c0 4.8-6.5 10.8-6.5 10.8z"/><circle cx="12" cy="9.7" r="2.3"/>',
    globe: '<circle cx="12" cy="12" r="8.5"/><path d="M3.5 12h17M12 3.5c2.5 2.6 3.5 5.4 3.5 8.5s-1 5.9-3.5 8.5c-2.5-2.6-3.5-5.4-3.5-8.5s1-5.9 3.5-8.5z"/>',
    calendar: '<rect x="3.5" y="5.25" width="17" height="15.5" rx="2.5"/><path d="M3.5 10.25h17M8 3.25v4M16 3.25v4"/>',
    notes: '<path d="M6 3.5h9l4 4v13H6z"/><path d="M15 3.5v4h4M9 12h7M9 16h7"/>',
    sketch: '<path d="M4 20l1-4.5L15.5 5a2.1 2.1 0 013 3L8 18.5z"/><path d="M13.5 7l3 3"/>',
    todo: '<rect x="3.5" y="3.5" width="17" height="17" rx="3"/><path d="M7.5 12l3 3 6-6.5"/>',
    list: '<path d="M9 6.5h11M9 12h11M9 17.5h11"/><circle cx="4.5" cy="6.5" r="1" class="f"/><circle cx="4.5" cy="12" r="1" class="f"/><circle cx="4.5" cy="17.5" r="1" class="f"/>',
    grid: '<rect x="4" y="4" width="6.5" height="6.5" rx="1.5"/><rect x="13.5" y="4" width="6.5" height="6.5" rx="1.5"/><rect x="4" y="13.5" width="6.5" height="6.5" rx="1.5"/><rect x="13.5" y="13.5" width="6.5" height="6.5" rx="1.5"/>',
    graph: '<path d="M3.75 3.75v16.5h16.5"/><path d="M7 16.5c3 0 3.5-9.5 6.5-9.5s3 5.5 6.5 5.5"/>',
    calculator: '<rect x="5" y="2.5" width="14" height="19" rx="2.5"/><rect x="8" y="5.5" width="8" height="4" rx="1"/><path d="M8.5 13h.01M12 13h.01M15.5 13h.01M8.5 16.5h.01M12 16.5h.01M15.5 16.5h.01" stroke-width="2.6"/>',
    koreader: '<path d="M5 3.5h12.5A1.5 1.5 0 0119 5v15.5H6.5A1.5 1.5 0 015 19z"/><path d="M5 19a1.7 1.7 0 011.7-1.7H19"/><path d="M9.6 6.8v7M14.4 6.8L9.8 10.6l4.6 3.2"/>',
    book: '<path d="M4 4.5h6a2 2 0 012 2v13a1.5 1.5 0 00-1.5-1.5H4z"/><path d="M20 4.5h-6a2 2 0 00-2 2v13a1.5 1.5 0 011.5-1.5H20z"/>',
    folder: '<path d="M3.5 6.5a2 2 0 012-2h4l2 2.5h7a2 2 0 012 2v8.5a2 2 0 01-2 2h-13a2 2 0 01-2-2z"/>',
    file: '<path d="M6 3.5h8l4 4v13H6z"/><path d="M14 3.5v4h4"/>',
    store: '<path d="M5 8h14l-1 12H6z"/><path d="M9 10.5V6.5a3 3 0 016 0v4"/>',
    sparkle: '<path d="M12 3v4.5M12 16.5V21M3 12h4.5M16.5 12H21M5.6 5.6l3.2 3.2M15.2 15.2l3.2 3.2M5.6 18.4l3.2-3.2M15.2 8.8l3.2-3.2"/>',
    star4: '<path d="M12 2.5c.8 5 4.5 8.7 9.5 9.5-5 .8-8.7 4.5-9.5 9.5-.8-5-4.5-8.7-9.5-9.5 5-.8 8.7-4.5 9.5-9.5z"/>',
    star: '<path d="M12 3.5l2.6 5.4 5.9.8-4.3 4.1 1 5.8L12 16.9l-5.2 2.7 1-5.8L3.5 9.7l5.9-.8z"/>',
    heart: '<path d="M12 20s-7.5-4.6-7.5-10A4.3 4.3 0 0112 7.3 4.3 4.3 0 0119.5 10c0 5.4-7.5 10-7.5 10z"/>',
    battery: '<rect x="2.5" y="7.5" width="17" height="9" rx="2"/><path d="M21.5 10.5v3"/>',
    wifi: '<path d="M2.5 9a14 14 0 0119 0M5.5 12.3a9.5 9.5 0 0113 0M8.6 15.5a5 5 0 016.8 0"/><circle cx="12" cy="18.6" r="1.1" class="f"/>',
    wifiOff: '<path d="M3 3l18 18M8.6 15.5a5 5 0 016.8 0M2.5 9a14 14 0 014.2-2.6M21.5 9a14 14 0 00-8.7-3.9M5.5 12.3a9.5 9.5 0 013.3-2"/><circle cx="12" cy="18.6" r="1.1" class="f"/>',
    light: '<circle cx="12" cy="12" r="4"/><path d="M12 2.5v2.5M12 19v2.5M2.5 12H5M19 12h2.5M5.3 5.3l1.8 1.8M16.9 16.9l1.8 1.8M5.3 18.7l1.8-1.8M16.9 7.1l1.8-1.8"/>',
    moon: '<path d="M19.5 14.5A8 8 0 019.5 4.5a8 8 0 1010 10z"/>',
    contrast: '<circle cx="12" cy="12" r="8.5"/><path d="M12 3.5v17a8.5 8.5 0 000-17z" class="f"/>',
    lock: '<rect x="5" y="10.5" width="14" height="10" rx="2"/><path d="M8 10.5V7.5a4 4 0 018 0v3"/>',
    unlock: '<rect x="5" y="10.5" width="14" height="10" rx="2"/><path d="M8 10.5V7.5a4 4 0 017.7-1.5"/>',
    power: '<path d="M12 3v8.5"/><path d="M7 6.2a7.5 7.5 0 1010 0"/>',
    repeat: '<path d="M17 2.5l3 3-3 3"/><path d="M20 5.5H8a4 4 0 00-4 4V11"/><path d="M7 21.5l-3-3 3-3"/><path d="M4 18.5h12a4 4 0 004-4V13"/>',
    refresh: '<path d="M19.5 12a7.5 7.5 0 01-13.3 4.8M4.5 12a7.5 7.5 0 0113.3-4.8"/><path d="M18 3.5v4h-4M6 20.5v-4h4"/>',
    trash: '<path d="M4.5 6.5h15M9.5 6.5V4h5v2.5M6.5 6.5l1 14h9l1-14"/><path d="M10 10.5v6M14 10.5v6"/>',
    edit: '<path d="M4 20h4L19 9l-4-4L4 16z"/><path d="M13.5 6.5l4 4"/>',
    pin: '<path d="M9 3.5h6l-1 5 3.5 3.5h-11L10 8.5z"/><path d="M12 12v8.5"/>',
    undo: '<path d="M9 14L4.5 9.5 9 5"/><path d="M4.5 9.5H14a5.5 5.5 0 010 11h-3"/>',
    redo: '<path d="M15 14l4.5-4.5L15 5"/><path d="M19.5 9.5H10a5.5 5.5 0 000 11h3"/>',
    eraser: '<path d="M8.5 20h11M4.6 15.4l9.9-9.9a2 2 0 012.8 0l2.2 2.2a2 2 0 010 2.8L11 19H8.2z"/><path d="M9.5 10.5l5 5"/>',
    send: '<path d="M4 12l16-8-6 16-2.5-6.5z"/><path d="M11.5 13.5L20 4"/>',
    info: '<circle cx="12" cy="12" r="8.5"/><path d="M12 11v5.5"/><circle cx="12" cy="7.8" r="1" class="f"/>',
    download: '<path d="M12 3.5v11M7.5 10l4.5 4.5 4.5-4.5M4.5 19.5h15"/>',
    upload: '<path d="M12 15V4M7.5 8.5L12 4l4.5 4.5M4.5 19.5h15"/>',
    // accessibility: a figure with open arms in a ring
    access: '<circle cx="12" cy="12" r="9.5"/><circle class="f" cx="12" cy="6.9" r="1.6"/><path d="M7.5 10h9M12 10v4.2l-2.6 4.3M12 14.2l2.6 4.3"/>',
    user: '<circle cx="12" cy="8" r="4"/><path d="M4.5 20.5c1-4 4-6 7.5-6s6.5 2 7.5 6"/>',
    kids: '<circle cx="8" cy="7" r="3.2"/><path d="M2.5 20.5c.5-4 2.6-6.4 5.5-6.4s5 2.4 5.5 6.4"/><circle cx="17.9" cy="11.6" r="2.2"/><path d="M14.8 20.5c.3-2.6 1.5-4.3 3.1-4.3s2.8 1.7 3.1 4.3"/>',
    bell: '<path d="M6 16.5V11a6 6 0 0112 0v5.5l1.5 1.5h-15z"/><path d="M10 20.5a2.2 2.2 0 004 0"/>',
    palette: '<path d="M12 3.5a8.5 8.5 0 100 17c1.2 0 1.7-.8 1.4-1.8-.4-1.3.4-2.4 1.8-2.4h1.8a3.5 3.5 0 003.5-3.5c0-5.1-3.8-9.3-8.5-9.3z"/><circle cx="7.5" cy="11" r="1.1" class="f"/><circle cx="10.5" cy="7.3" r="1.1" class="f"/><circle cx="15" cy="7.8" r="1.1" class="f"/>',
    text: '<path d="M5 6.5V4.5h14v2M12 4.5v15M9 19.5h6"/>',
    image: '<rect x="3.5" y="4.5" width="17" height="15" rx="2"/><circle cx="9" cy="9.5" r="1.7"/><path d="M20.5 15.5l-5-5-10 9"/>',
    camera: '<path d="M3.5 8.5a2 2 0 012-2h2.2l1.6-2.5h5.4l1.6 2.5h2.2a2 2 0 012 2v9a2 2 0 01-2 2h-13a2 2 0 01-2-2z"/><circle cx="12" cy="13" r="3.6"/>',
    leaf: '<path d="M5 19c0-8 5-14 15-14 0 10-6 15-14 15"/><path d="M5 19c3-4 6-6.5 9.5-8.5"/>',
    game: '<path d="M7 8h10a4.5 4.5 0 014.5 4.5V15a3 3 0 01-5.4 1.8L15 15.5H9l-1.1 1.3A3 3 0 012.5 15v-2.5A4.5 4.5 0 017 8z"/><path d="M7.5 10.5v3M6 12h3"/><circle cx="15.5" cy="11" r=".9" class="f"/><circle cx="17.5" cy="13" r=".9" class="f"/>',
    tiles: '<rect x="3.5" y="3.5" width="17" height="17" rx="2"/><path d="M12 3.5v17M3.5 12h17"/><rect x="6" y="6" width="3.5" height="3.5" class="f"/>',
    mine: '<circle cx="12" cy="12" r="5.6" class="f"/><path d="M12 3.5v17M3.5 12h17M6.3 6.3l11.4 11.4M17.7 6.3L6.3 17.7"/>',
    nonogram: '<rect x="3.5" y="3.5" width="17" height="17" rx="1.5"/><path d="M9.2 3.5v17M14.8 3.5v17M3.5 9.2h17M3.5 14.8h17"/><rect x="9.2" y="3.5" width="5.6" height="5.7" class="f"/><rect x="3.5" y="9.2" width="11.3" height="5.6" class="f"/><rect x="9.2" y="14.8" width="5.6" height="5.7" class="f"/>',
    chess: '<path d="M6.5 20.5h11M8 20.5c0-3.2 1.6-4.8 3.6-6.6l-3.1.4-2-2.2 4-5.6.6-2.5 1.8 1.6c3.4.9 5.4 4.6 4.9 14.9"/><circle cx="11" cy="9.4" r=".8" class="f"/>',
    link: '<path d="M10.2 13.8a3.6 3.6 0 005.1 0l3.3-3.3a3.6 3.6 0 00-5.1-5.1l-1.4 1.4"/><path d="M13.8 10.2a3.6 3.6 0 00-5.1 0l-3.3 3.3a3.6 3.6 0 005.1 5.1l1.4-1.4"/>',
    // NoirOS's games
    sudoku: '<rect x="3.5" y="3.5" width="17" height="17" rx="2"/><path stroke-width="1.5" d="M9.2 3.5v17M14.8 3.5v17M3.5 9.2h17M3.5 14.8h17"/><path stroke="none" fill="currentColor" d="M4 4h5v5H4zM9.4 9.4h5.2v5.2H9.4zM15 15h5v5h-5z"/>',
    crate: '<rect x="3.8" y="3.8" width="16.4" height="16.4" rx="1.6"/><path stroke-width="1.8" d="M3.8 8.2h16.4M3.8 15.8h16.4M7.5 8.2l9 7.6"/>',
    pixels: '<rect x="3.5" y="3.5" width="17" height="17" rx="2"/><path stroke="none" fill="currentColor" d="M7 7.2h3.4v1.7h3.2V7.2H17v1.7h1.6v3.4H17V14h-1.7v1.7h-1.6v1.6h-3.4v-1.6H8.7V14H7v-1.7H5.4V8.9H7z"/>',
    discs: '<circle cx="8.8" cy="8.8" r="5.3" class="f"/><circle cx="15.2" cy="15.2" r="5.3"/>',
    maze: '<path d="M3.5 8.5v-5h17v17h-17v-7"/><path d="M8.5 3.5v5M8.5 13.5h7v-5h-3M12 20.5v-3"/>',
    puzzle: '<path d="M4 7h4.3a2.4 2.4 0 114.4 0H17v4.3a2.4 2.4 0 110 4.4V20H4z"/>',
    // the Store's own apps, one pictogram each (the owner: "unique, UI
    // consistent icons"; Sudoku had the jigsaw piece, Solitaire the gamepad,
    // Units the calculator and Word search the magnifier)
    sudoku: '<rect x="3.5" y="3.5" width="17" height="17" rx="2"/><path d="M9.2 3.5v2M14.8 3.5v2M9.2 18.5v2M14.8 18.5v2M3.5 9.2h2M18.5 9.2h2M3.5 14.8h2M18.5 14.8h2"/><path d="M9.7 8.4h4.6l-2.5 3.2a2.6 2.6 0 11-2.4 3.5"/>',
    solitaire: '<rect x="5.5" y="3" width="13" height="18" rx="2"/><path d="M12 7.8c-1.4 1.8-3 2.8-3 4.4a1.7 1.7 0 003 1.1 1.7 1.7 0 003-1.1c0-1.6-1.6-2.6-3-4.4z" class="f"/><path d="M12 13.5v3M10.7 16.6h2.6"/>',
    ruler: '<rect x="2.5" y="7.5" width="19" height="9" rx="1.5"/><path d="M6.4 7.5v3M10.1 7.5v4.5M13.9 7.5v3M17.6 7.5v4.5"/>',
    wordsearch: '<path d="M12 5h.01M19 5h.01M5 12h.01M19 12h.01M5 19h.01M12 19h.01" stroke-width="2.5"/><path d="M5.6 5.6l12.8 12.8" stroke-width="4.8"/>',
    widgets: '<rect x="3.5" y="3.5" width="7" height="7" rx="1.5"/><rect x="13.5" y="3.5" width="7" height="7" rx="3.5"/><rect x="3.5" y="13.5" width="7" height="7" rx="1.5"/><rect x="13.5" y="13.5" width="7" height="7" rx="1.5"/>',
    code: '<path d="M8.5 7L3.5 12l5 5M15.5 7l5 5-5 5M13.5 4.5l-3 15"/>',
    remote: '<circle cx="12" cy="12" r="1.3" class="f"/><path d="M8.68 8.68a4.7 4.7 0 000 6.65M15.32 8.68a4.7 4.7 0 010 6.65M5.71 5.71a8.9 8.9 0 000 12.59M18.29 5.71a8.9 8.9 0 010 12.59"/>',
    keyboard: '<rect x="2.5" y="6" width="19" height="12" rx="2"/><path d="M6 9.5h.01M9.5 9.5h.01M13 9.5h.01M16.5 9.5h.01M7.5 14.5h9" stroke-width="2.4"/>',
    filter: '<path d="M3.5 5h17l-6.5 7.5v6l-4 2v-8z"/>',
    cook: '<path d="M4.5 10.2h15v6a3 3 0 01-3 3h-9a3 3 0 01-3-3z"/><path d="M2.5 10.2h19M9 7.2c0-1.2 1.2-1.2 1.2-2.4M14 7.2c0-1.2 1.2-1.2 1.2-2.4"/>',
    ticket: '<path d="M3.5 7a1 1 0 011-1h15a1 1 0 011 1v3a2 2 0 000 4v3a1 1 0 01-1 1h-15a1 1 0 01-1-1v-3a2 2 0 000-4z"/><path d="M15 6.5v2M15 11v2M15 15.5v2"/>',
    cards: '<rect x="3.5" y="7.5" width="13" height="12.5" rx="1.5"/><path d="M7.5 7.5v-2A1.5 1.5 0 019 4h10a1.5 1.5 0 011.5 1.5v10A1.5 1.5 0 0119 17h-2.5"/>',
    dots: '<circle cx="6" cy="6" r="1.3" class="f"/><circle cx="12" cy="6" r="1.3" class="f"/><circle cx="18" cy="6" r="1.3" class="f"/><circle cx="6" cy="12" r="1.3" class="f"/><circle cx="12" cy="12" r="1.3" class="f"/><circle cx="18" cy="12" r="1.3" class="f"/><circle cx="6" cy="18" r="1.3" class="f"/><circle cx="12" cy="18" r="1.3" class="f"/><circle cx="18" cy="18" r="1.3" class="f"/>',
    music: '<path d="M9.5 18V5.5l10-2v12"/><circle cx="7" cy="18" r="2.5"/><circle cx="17" cy="15.5" r="2.5"/>',
    tag: '<path d="M3.5 12.5V4.5a1 1 0 011-1h8l8 8-9 9z"/><circle cx="8" cy="8" r="1.3" class="f"/>',
    sun: '<circle cx="12" cy="12" r="4"/><path d="M12 2.5v2.5M12 19v2.5M2.5 12H5M19 12h2.5M5.3 5.3l1.8 1.8M16.9 16.9l1.8 1.8M5.3 18.7l1.8-1.8M16.9 7.1l1.8-1.8"/>',
    cloud: '<path d="M7 18.5h10.5a4 4 0 00.4-8 6 6 0 00-11.6 1.3A3.4 3.4 0 007 18.5z"/>',
    'cloud-sun': '<path d="M8 5.5V3.5M3.5 10h-2M4.8 6.8L3.4 5.4M12.6 6.4L14 5"/><path d="M5.5 11.5a3.8 3.8 0 016.6-3"/><path d="M9 20h9a3.5 3.5 0 00.3-7 5.2 5.2 0 00-10 1.1A3 3 0 009 20z"/>',
    'cloud-moon': '<path d="M5.2 12.2A5.4 5.4 0 018.6 3.2a5 5 0 005.6 5.2"/><path d="M9 20h9a3.5 3.5 0 00.3-7 5.2 5.2 0 00-10 1.1A3 3 0 009 20z"/>',
    rain: '<path d="M7 14.5h10.5a4 4 0 00.4-8 6 6 0 00-11.6 1.3A3.4 3.4 0 007 14.5z"/><path d="M8.5 17.5l-1 3M12.5 17.5l-1 3M16.5 17.5l-1 3"/>',
    drizzle: '<path d="M7 14.5h10.5a4 4 0 00.4-8 6 6 0 00-11.6 1.3A3.4 3.4 0 007 14.5z"/><path d="M9 18v1M12 19v1M15 18v1" stroke-width="2.4"/>',
    snow: '<path d="M7 14.5h10.5a4 4 0 00.4-8 6 6 0 00-11.6 1.3A3.4 3.4 0 007 14.5z"/><path d="M8.5 18.5h.01M12 20h.01M15.5 18.5h.01M10 21.5h.01M14 21.5h.01" stroke-width="2.6"/>',
    storm: '<path d="M7 14.5h10.5a4 4 0 00.4-8 6 6 0 00-11.6 1.3A3.4 3.4 0 007 14.5z"/><path d="M12.5 14.5l-2 3.5h3l-2 3.5"/>',
    fog: '<path d="M4 9.5h16M6 13.5h12M4 17.5h16"/>',
    wind: '<path d="M3 9h11a3 3 0 10-3-3M3 15h15a3 3 0 11-3 3"/>',
    drop: '<path d="M12 3.5s6 6.4 6 10.5a6 6 0 01-12 0c0-4.1 6-10.5 6-10.5z"/>',
    stopwatch: '<circle cx="12" cy="13.5" r="7.5"/><path d="M12 13.5l3-3M10 2.5h4M12 2.5V6"/>',
    bookmark: '<path d="M6.5 3.5h11v17l-5.5-4-5.5 4z"/>',
    flag: '<path d="M5 21V4M5 4.5h11l-2 4 2 4H5"/>',
    play: '<path d="M7 4.5v15l12-7.5z"/>',
    pause: '<path d="M8 5v14M16 5v14"/>',
    stop: '<rect x="6" y="6" width="12" height="12" rx="1.5"/>',
    copy: '<rect x="8" y="8" width="12" height="12" rx="2"/><path d="M16 8V5.5a1.5 1.5 0 00-1.5-1.5h-9A1.5 1.5 0 004 5.5v9A1.5 1.5 0 005.5 16H8"/>',
    qr: '<rect x="3.5" y="3.5" width="6" height="6" rx="1"/><rect x="14.5" y="3.5" width="6" height="6" rx="1"/><rect x="3.5" y="14.5" width="6" height="6" rx="1"/><path d="M14.5 14.5h2.5v2.5M20.5 14.5v.01M14.5 20.5h.01M17.5 20.5h3v-3"/>',
    share: '<circle cx="18" cy="5.5" r="2.5"/><circle cx="6" cy="12" r="2.5"/><circle cx="18" cy="18.5" r="2.5"/><path d="M8.2 10.8l7.6-4.1M8.2 13.2l7.6 4.1"/>',
    github: '<path d="M9 19c-4 1.3-4-2-5.5-2.5M14.5 21v-3.4a3 3 0 00-.8-2.3c2.8-.3 5.8-1.4 5.8-6.2a4.8 4.8 0 00-1.3-3.3 4.5 4.5 0 00-.1-3.3s-1-.3-3.4 1.3a11.6 11.6 0 00-6.1 0C6.2 2.2 5.2 2.5 5.2 2.5a4.5 4.5 0 00-.1 3.3 4.8 4.8 0 00-1.3 3.3c0 4.8 3 5.9 5.8 6.2a3 3 0 00-.8 2.3V21"/>',
    news: '<path d="M4 4.5h12.5v13a2 2 0 002 2H6a2 2 0 01-2-2z"/><path d="M16.5 9H20v8.5a2 2 0 01-2 2M7.5 8.5H13M7.5 12H13M7.5 15.5H11"/>',
    rss: '<path d="M5 11a8 8 0 018 8M5 5a14 14 0 0114 14"/><circle cx="6" cy="18" r="1.4" class="f"/>',
    highlight: '<path d="M14.5 4l5.5 5.5-8.5 8.5H6v-5.5z"/><path d="M11.8 6.7l5.5 5.5"/><path d="M4 21h16"/>',
    quote: '<path d="M6 17.5c-1.4-1-2-2.6-2-4.4C4 9.8 6 7.4 9 6.5M15 17.5c-1.4-1-2-2.6-2-4.4 0-3.3 2-5.7 5-6.6"/><circle cx="7" cy="15" r="2.5"/><circle cx="16" cy="15" r="2.5"/>',
    exit: '<path d="M14 4.5h4.5a1.5 1.5 0 011.5 1.5v12a1.5 1.5 0 01-1.5 1.5H14M10 16.5L5.5 12 10 7.5M5.5 12H15"/>',
    dot: '<circle cx="12" cy="12" r="3" class="f"/>',
    selftest: '<rect x="5" y="4.5" width="14" height="16.5" rx="2"/><path d="M9 4.5V3h6v1.5"/><path d="M8.5 13l2.5 2.5 4.5-5"/>',
    laptop: '<rect x="5" y="5.25" width="14" height="10" rx="1.5"/><path d="M2.5 18.75h19"/>',
    // The Companion, where nobody lives here yet: a paw. Then the egg, and of a hatched one its own head
    // from the front, one feature each (KOS.face chooses). The owner's pick, 29 Dec 2026: "the set one
    // with either the egg or paw with lines".
    // Redrawn the same day ("needs to be smoother"; the third fox was chosen): one soft outline of the full
    // weight, finer lines inside it, round eyes. An inner line of the full weight clogs at a row's size.
    pet: '<path d="M12 12.2c2.7 0 5.3 2.7 5.3 5.2 0 1.8-1.2 2.9-2.8 2.9-1 0-1.6-.4-2.5-.4s-1.5.4-2.5.4c-1.6 0-2.8-1.1-2.8-2.9 0-2.5 2.6-5.2 5.3-5.2z"/><g stroke-width="1.7"><ellipse cx="4.5" cy="11.6" rx="1.95" ry="2.5"/><ellipse cx="8.9" cy="5.8" rx="2.05" ry="2.7"/><ellipse cx="15.1" cy="5.8" rx="2.05" ry="2.7"/><ellipse cx="19.5" cy="11.6" rx="1.95" ry="2.5"/></g>',
    'pet-egg': '<path d="M12 3c3.8 0 7 5.2 7 10.2 0 4.4-3 7.6-7 7.6s-7-3.2-7-7.6C5 8.2 8.2 3 12 3z"/><path stroke-width="1.7" d="M5.4 12.2L8 14l2-2.2 2 2.2 2-2.2 2 2.2 2.6-1.8"/>',
    'pet-owl': '<path d="M4 3.9C6 5 8.4 5.5 12 5.5S18 5 20 3.9c.2 2.9.3 5.9.3 8.9 0 4.7-3.5 8-8.3 8s-8.3-3.3-8.3-8c0-3 .1-6 .3-8.9z"/><circle cx="8.7" cy="11.2" r="2.5" stroke-width="1.4"/><circle cx="15.3" cy="11.2" r="2.5" stroke-width="1.4"/><circle cx="8.7" cy="11.2" r="1.05" class="f"/><circle cx="15.3" cy="11.2" r="1.05" class="f"/><path stroke-width=".8" d="M10.9 15.2h2.2L12 17.2z" fill="currentColor"/>',
    'pet-fox': '<path d="M4 3.4c2.1.6 4 1.8 5.3 3.4 1.8-.4 3.6-.4 5.4 0 1.3-1.6 3.2-2.8 5.3-3.4.7 2.6.8 4.8.6 7-.1 1.2.7 1.9.7 3.1 0 2.5-5.1 7.3-9.3 7.3s-9.3-4.8-9.3-7.3c0-1.2.8-1.9.7-3.1-.2-2.2-.1-4.4.6-7z"/><path stroke-width=".8" d="M6 6.3l1.9 1.4L6 9.1zM18 6.3l-1.9 1.4L18 9.1z" fill="currentColor"/><circle cx="8.5" cy="12.4" r="1.2" class="f"/><circle cx="15.5" cy="12.4" r="1.2" class="f"/><ellipse cx="12" cy="17.1" rx="1.65" ry="1.25" class="f"/>',
    'pet-blot': '<path d="M10.9 3.5c.6-.8 1.6-.8 2.2 0 3.6 4.6 6 7.4 6 10.7a7.1 7.1 0 01-14.2 0c0-3.3 2.4-6.1 6-10.7z"/><circle cx="9.3" cy="13.3" r="1.15" class="f"/><circle cx="14.7" cy="13.3" r="1.15" class="f"/><path stroke-width="1.6" d="M10 16.6c1.2 1 2.8 1 4 0"/>',
    'pet-cat': '<path d="M5 3.6c1.7.4 3.2 1.1 4.5 2.1 1.7-.3 3.3-.3 5 0 1.3-1 2.8-1.7 4.5-2.1.4 1.7.5 3.5.3 5.3.4 1.2.6 2.5.6 3.9 0 4.7-3.1 7.8-7.9 7.8s-7.9-3.1-7.9-7.8c0-1.4.2-2.7.6-3.9C4.5 7.1 4.6 5.3 5 3.6z"/><circle cx="8.7" cy="13" r="1.15" class="f"/><circle cx="15.3" cy="13" r="1.15" class="f"/><ellipse cx="12" cy="16" rx="1.3" ry="0.95" class="f"/><path stroke-width="1.4" d="M12 6v2.7M9.3 6.6v1.2M14.7 6.6v1.2"/><path stroke-width="1.5" d="M1.3 13.1l2.2.3M1.7 16.9l2.3-.6M22.7 13.1l-2.2.3M22.3 16.9l-2.3-.6"/>',
    'pet-hedgehog': '<path d="M7.6 18.5L3.6 18.1L4.6 15.1L2.1 13.2L4.5 11.1L3.3 8.1L6.5 7.5L7 4.4L10 5.5L12 3L14 5.5L17 4.4L17.5 7.5L20.7 8.1L19.5 11.1L21.9 13.2L19.4 15.1L20.4 18.1L16.4 18.5"/><circle cx="12" cy="15.6" r="5"/><circle cx="10.1" cy="14.8" r="1" class="f"/><circle cx="13.9" cy="14.8" r="1" class="f"/><ellipse cx="12" cy="17.4" rx="1.1" ry="0.85" class="f"/>',
    'pet-tortoise': '<path d="M3.7 14.8C3.7 8.1 7.2 3.7 12 3.7s8.3 4.4 8.3 11.1"/><path d="M7.5 14.8H2.9M16.5 14.8h4.6"/><path d="M5.2 18.8h.8M18.8 18.8h-.8"/><circle cx="12" cy="16.5" r="4"/><circle cx="10.55" cy="15.9" r="0.75" class="f"/><circle cx="13.45" cy="15.9" r="0.75" class="f"/><path stroke-width="1.1" d="M10.9 17.6c.7.6 1.5.6 2.2 0"/><path stroke-width="1.4" d="M12 4.6v1.9M5.7 8.5l2.7.7v3.2M18.3 8.5l-2.7.7v3.2M8.4 9.2L12 6.5l3.6 2.7"/>',
    'pet-worm': '<path d="M4.7 14.3c.1 4.2 3.3 6.7 8 6.7 5 0 8.3-2.8 8.3-6.7a2.6 2.6 0 00-5.2 0c0 1.3-1.4 1.9-2.6 1.2"/><circle cx="9" cy="10.3" r="5.6"/><path stroke-width="1.6" d="M7.2 4.8L6.1 2.9M10.8 4.8l1.1-1.9"/><circle cx="5.9" cy="2.6" r=".95" class="f"/><circle cx="12.1" cy="2.6" r=".95" class="f"/><circle cx="7" cy="10" r="1.75" stroke-width="1.3"/><circle cx="11" cy="10" r="1.75" stroke-width="1.3"/><path stroke-width="1.5" d="M10.7 17.3l-.9 2.7M14.8 17.5l.9 2.7"/>',
    'pet-bird': '<path d="M12 6c4.6 0 7.8 3.1 7.8 7.4s-3.2 7.4-7.8 7.4-7.8-3.1-7.8-7.4S7.4 6 12 6z"/><path stroke-width="1.7" d="M12 5.2V2.5M10.1 5.3C9.8 4.2 9 3.5 7.8 3.2M13.9 5.3c.3-1.1 1.1-1.8 2.3-2.1"/><circle cx="8.6" cy="12" r="1.15" class="f"/><circle cx="15.4" cy="12" r="1.15" class="f"/><path stroke-width="1" d="M10 14.2h4l-2 2.7z" fill="currentColor"/>',
    'pet-hamster': '<path d="M4.9 9.3a3 3 0 113.7-4.2M19.1 9.3a3 3 0 10-3.7-4.2"/><path d="M12 4.5c3.7 0 6.3 1.9 7 5 1.5 1.2 2.3 2.8 2.3 4.6 0 4-3.8 6.5-9.3 6.5s-9.3-2.5-9.3-6.5c0-1.8.8-3.4 2.3-4.6.7-3.1 3.3-5 7-5z"/><circle cx="8.6" cy="11.2" r="1.15" class="f"/><circle cx="15.4" cy="11.2" r="1.15" class="f"/><ellipse cx="12" cy="14" rx="1.2" ry="0.9" class="f"/><path stroke-width="1.4" d="M10 16c.9.8 1.7.6 2-.4.3 1 1.1 1.2 2 .4"/>',
    'pet-rabbit': '<path d="M10.9 9.3c-.1-3.5-1.3-6.9-3.2-6.9-2.2 0-1.9 5 .3 7.9-1.7 1.1-2.6 2.8-2.6 4.7 0 3.5 2.9 6.1 6.6 6.1s6.6-2.6 6.6-6.1c0-1.9-.9-3.6-2.6-4.7 2.2-2.9 2.5-7.9.3-7.9-1.9 0-3.1 3.4-3.2 6.9-.7-.1-1.5-.1-2.2 0z"/><circle cx="9.3" cy="14" r="1.1" class="f"/><circle cx="14.7" cy="14" r="1.1" class="f"/><ellipse cx="12" cy="16.3" rx="1.1" ry="0.8" class="f"/><path stroke-width="1.2" d="M10.5 18.1c.7.6 1.3.4 1.5-.4.2.8.8 1 1.5.4"/>',
    cpu: '<rect x="6" y="6" width="12" height="12" rx="2"/><rect x="9.5" y="9.5" width="5" height="5"/><path d="M9.5 3v3M14.5 3v3M9.5 18v3M14.5 18v3M3 9.5h3M3 14.5h3M18 9.5h3M18 14.5h3"/>',
    // the AI that runs on the owner's computer (Local AI): a monitor with a spark on it, the owner's
    // pick of nine (28 Dec 2026). 18 of the 24 wide and 17 high; "laptop" stood there before, 19 by
    // 13.5 with a screen of 14 by 10, and looked smaller than its neighbours on Home.
    kindleai: '<rect x="4.5" y="2" width="15" height="20" rx="1.8"/><path d="M4.5 18.2h15"/><path class="f" d="M12 6.5c.3 1.9 1.7 3.3 3.6 3.6-1.9.3-3.3 1.7-3.6 3.6-.3-1.9-1.7-3.3-3.6-3.6 1.9-.3 3.3-1.7 3.6-3.6z"/>',
    localai: '<path d="M8.8 14.6H3.9a1.8 1.8 0 01-1.8-1.8V4.6a1.8 1.8 0 011.8-1.8h12.2a1.8 1.8 0 011.8 1.4"/><path d="M4.4 18.8h4.4"/><rect x="12.4" y="7.6" width="9.6" height="13.6" rx="1.6"/><path class="f" d="M12.4 17.35h1.05a.55 .55 0 0 0 .55 .55h6.4a.55 .55 0 0 0 .55 -.55H22v2.25a1.6 1.6 0 01-1.6 1.6H14a1.6 1.6 0 01-1.6-1.6z"/><path class="f" d="M17.2 10.18C17.46 11.64 18.84 13.02 20.3 13.28C18.84 13.54 17.46 14.92 17.2 16.38C16.94 14.92 15.56 13.54 14.1 13.28C15.56 13.02 16.94 11.64 17.2 10.18z"/>', // (the app: a computer and this Kindle; pcai and kindleai are the one or the other)
    pcai: '<rect x="3" y="3.5" width="18" height="13" rx="1.8"/><path d="M8 20.5h8M12 16.5v4"/><path class="f" d="M12 6.4c.3 1.9 1.7 3.3 3.6 3.6-1.9.3-3.3 1.7-3.6 3.6-.3-1.9-1.7-3.3-3.6-3.6 1.9-.3 3.3-1.7 3.6-3.6z"/>',
    translate: '<path d="M3.25 5.85h9.5M7.95 3.65v2.2M10.95 5.85c-.7 3.4-3 6.2-6.7 7.8M5.25 8.85c1.2 2.2 3 3.8 5.3 4.8M12.25 20.35l4.2-10 4.3 10M13.75 16.85h5.5"/>',
    ask: '<path d="M4 4.5h16v12H9.5L5 20.5v-4H4z"/><path d="M10 8.9a2.1 2.1 0 114.1.6c0 1.3-2 1.5-2 2.8M12.1 14.2h.01"/>',
    chat: '<path d="M4 5.5h16v11H9.5L5 20v-3.5H4z"/>',
    brain: '<path d="M9 4.5a3 3 0 00-3 3 3 3 0 00-2 5 3 3 0 002 5 3 3 0 006 .5V5.5A2.5 2.5 0 009 4.5zM15 4.5a3 3 0 013 3 3 3 0 012 5 3 3 0 01-2 5 3 3 0 01-6 .5"/>',
    web: '<circle cx="12" cy="12" r="8.5"/><path d="M15.8 8.2l-2.3 5.3-5.3 2.3 2.3-5.3z"/>',
    wiki: '<path d="M2.5 5l4.25 14L12 8.5 17.25 19 21.5 5"/>',
    dictionary: '<path d="M5 4.5A1.5 1.5 0 016.5 3H19v15H6.5A1.5 1.5 0 005 19.5z"/><path d="M5 19.5A1.5 1.5 0 006.5 21H19v-3M9.5 12.5l2.5-6 2.5 6M10.3 10.7h3.4"/>',
    habit: '<rect x="3.5" y="4.5" width="17" height="16" rx="2.5"/><path d="M3.5 9.5h17"/><path d="M8 13.5l1.7 1.7L13 12" /><path d="M15.5 14h1.5"/>',
    journal: '<path d="M6 3.5h11.5a1.5 1.5 0 011.5 1.5v14a1.5 1.5 0 01-1.5 1.5H6z"/><path d="M6 3.5v17M9.5 8h6M9.5 11.5h6"/>',
    focus: '<circle cx="12" cy="12" r="8.5"/><circle cx="12" cy="12" r="4.5"/><circle cx="12" cy="12" r="1" class="f"/>',
    // the on-screen keyboard's own keys
    shift: '<path d="M12 4l7.5 8H15.5v6.5h-7V12H4.5z"/>',
    'shift-lock': '<path d="M12 3l7.5 8H15.5v5h-7v-5H4.5z" class="f"/><path d="M8.5 20.5h7"/>',
    backspace: '<path d="M8.5 5.5H20a1 1 0 011 1v11a1 1 0 01-1 1H8.5L3 12z"/><path d="M11.5 9.5l5 5M16.5 9.5l-5 5"/>',
    enter: '<path d="M19.5 5v6.5a3 3 0 01-3 3H5.5"/><path d="M9.5 10.5l-4 4 4 4"/>',
    'kbd-hide': '<rect x="3" y="3" width="18" height="11.5" rx="2"/><path d="M7 7h.01M10.3 7h.01M13.7 7h.01M17 7h.01M8.5 10.8h7" stroke-width="2.3"/><path d="M8.5 18l3.5 3.5 3.5-3.5"/>',
    // the Wall's Home Assistant tiles
    bulb: '<path d="M9 17.5h6M10 21h4"/><path d="M12 3a6 6 0 00-3.6 10.8c.7.6 1.1 1.4 1.1 2.2v1.5h5V16c0-.8.4-1.6 1.1-2.2A6 6 0 0012 3z"/>',
    toggle: '<rect x="2.5" y="7" width="19" height="10" rx="5"/><circle cx="16.5" cy="12" r="2.6" class="f"/>',
    // the Calculator's converters: kinds of unit, money, a shop's receipt
    receipt: '<path d="M5.5 3v18l2.2-1.6 2.1 1.6 2.2-1.6 2.2 1.6 2.1-1.6 2.2 1.6V3z"/><path d="M9 8h6M9 12h6"/>',
    coins: '<ellipse cx="9" cy="7" rx="5.8" ry="3"/><path d="M3.2 7v5c0 1.7 2.4 3 5.8 3"/><path d="M3.2 12v5c0 1.7 2.4 3 5.8 3"/><circle cx="16.3" cy="15.3" r="5"/><path d="M16.3 13.4v3.8"/>',
    weight: '<circle cx="12" cy="6" r="2.7"/><path d="M7 8.7h10l3 11.8H4z"/>',
    beaker: '<path d="M8 3.5h8M9.5 3.5v6L4.8 18a1.7 1.7 0 001.5 2.5h11.4a1.7 1.7 0 001.5-2.5l-4.7-8.5v-6"/><path d="M7.2 14.5h9.6"/>',
    area: '<rect x="3.5" y="3.5" width="17" height="17" rx="1.5"/><path d="M3.5 11.5l8-8M4.2 19.8L19.8 4.2M12.5 20.5l8-8"/>',
    gauge: '<path d="M4.9 18.5a9.3 9.3 0 1114.2 0"/><path d="M12 13l3.8-4.3"/><circle cx="12" cy="13" r="1"/>',
    bolt: '<path d="M13.2 2.5L5 13.5h6l-1.2 8L18 10.5h-6z"/>',
    press: '<path d="M4 20h16M4 15.5h16"/><path d="M12 3v8.5M8.5 8.2l3.5 3.5 3.5-3.5"/>',
    fuel: '<path d="M4.5 20.5V5a1.5 1.5 0 011.5-1.5h6A1.5 1.5 0 0113.5 5v15.5M3 20.5h12M7 7.5h4"/><path d="M13.5 12h1.5a1.5 1.5 0 011.5 1.5v3a1.7 1.7 0 003.4 0V9.5L16.7 6"/>',
    disk: '<ellipse cx="12" cy="6" rx="7.5" ry="3"/><path d="M4.5 6v12c0 1.7 3.4 3 7.5 3s7.5-1.3 7.5-3V6M4.5 12c0 1.7 3.4 3 7.5 3s7.5-1.3 7.5-3"/>',
    plug: '<path d="M9 3v5M15 3v5M6.5 8h11v3.5a5.5 5.5 0 01-11 0zM12 17v4"/>',
    swap: '<path d="M8 4v16M4.5 7.5L8 4l3.5 3.5M16 20V4M12.5 16.5L16 20l3.5-3.5"/>',
    bowl: '<path d="M3.5 11h17a8.5 8.5 0 01-17 0z"/><path d="M9.6 7.8c0-1.6 1.3-1.6 1.3-3.3M13.1 7.8c0-1.6 1.3-1.6 1.3-3.3"/>',
    ball: '<circle cx="12" cy="12" r="8.5"/><path d="M5.2 6.9c3.6 2.6 10 2.6 13.6 0M5.2 17.1c3.6-2.6 10-2.6 13.6 0"/>',
    aid: '<rect x="3.5" y="3.5" width="17" height="17" rx="3.5"/><path d="M12 8v8M8 12h8"/>',
    umbrella: '<path d="M3.5 12a8.5 8.5 0 0117 0z"/><path d="M12 12v6.4a2.1 2.1 0 01-4.2 0"/>',
    bubbles: '<circle cx="9.2" cy="14.4" r="5.2"/><circle cx="16.7" cy="7.7" r="3.3"/><circle cx="17.7" cy="17.1" r="2.1"/>',
    towel: '<path d="M3.5 5.5h17"/><path d="M7 5.5v13h10v-13"/><path d="M7 15h10"/>',
    thermo: '<path d="M14 14.6V4.5a2 2 0 00-4 0v10.1a4 4 0 104 0z"/><path d="M12 9v7.5"/>',
    door: '<path d="M6 21V4.5A1.5 1.5 0 017.5 3h9A1.5 1.5 0 0118 4.5V21M3.5 21h17"/><circle cx="14.5" cy="12.5" r="1" class="f"/>',
    wall: '<rect x="3" y="3" width="18" height="18" rx="2"/><path d="M3 10h18M12 10v11"/>',
    // games with the Companion (ui/js/petgames.js): a stone, a sheet, scissors, and the stick it fetches
    rock: '<path d="M4.1 15.05l1.9-6 5.2-4.4 6 1.1 2.7 4.7-.9 6-3.6 2.9H7.2z"/><path d="M11.2 4.65l1.5 5.4 7.2.4M12.7 10.05l-2.7 5"/>',
    paper: '<rect x="5.5" y="3.5" width="13" height="17" rx="1.5"/><path d="M8.7 8h6.6M8.7 12h6.6M8.7 16h4"/>',
    scissors: '<circle cx="6.3" cy="7" r="2.7"/><circle cx="6.3" cy="17" r="2.7"/><path d="M8.6 8.5L20.5 17M8.6 15.5L20.5 7"/>',
    stick: '<path d="M4 19L20 5M8.4 15.2l-3.6-.9M14.2 10.1l.7-3.7"/>'
  };

  KOS.icons = I;
  // Each icon's drawn ink, measured, moved onto the grid's centre (12, 12):
  // the paths keep their shapes, the offsets make every icon sit centred in
  // its box (tools: the ink-centre check in the round's notes).
  var OFF = {
    coins: [-0.25, -0.15], weight: [0, 0.1], gauge: [0, 1.15], bolt: [0.5, 0], press: [0, 0.5], fuel: [0.55, 0],
    back: [0.5, 0], forward: [-0.5, 0], search: [-0.5, -0.5], alarm: [0, 0.5],
    timer: [-0.25, 0.25], place: [0, 0.15], notes: [-0.5, 0], sketch: [0.45, -0.2],
    list: [-0.3, 0], store: [0, 0.25], star: [0, 0.45], heart: [0, -0.95], wifi: [0, 0.05],
    moon: [0.3, -0.3], power: [0, 0.85], trash: [0, -0.25], edit: [0.5, -0.5], undo: [0, -0.75],
    redo: [0, -0.75], eraser: [-0.35, -0.5], download: [0, 0.5], upload: [0, 0.25],
    user: [0, -0.25], kids: [0.25, -0.15], bell: [0, -1.4], camera: [0, 0.25], leaf: [-0.5, -0.5],
    game: [0, -1], chess: [-0.2, -0.25], puzzle: [-0.15, 0.15], filter: [0, -0.75],
    cloud: [-0.7, -0.55], rain: [-0.7, 0.5], drizzle: [-0.7, 0.7], snow: [-0.7, -0.1],
    storm: [-0.7, 0], fog: [0, -1.5], drop: [0, 0.25], stopwatch: [0, 0.25], flag: [1.5, -0.5],
    play: [-1, 0], github: [0.5, 0.25], rss: [0, 0], highlight: [0, -0.5], quote: [0.75, 0],
    exit: [-0.75, 0], chat: [0, -0.75], ask: [0, -0.5], brain: [0, -0.55], habit: [0, -0.5], journal: [-0.5, 0],
    shift: [0, 0.75], enter: [-0.5, 0.25],
    'pet-egg': [0, 0.1], 'pet-owl': [0, -0.35], 'pet-fox': [0, -0.1], 'pet-blot': [0, -0.1], 'pet-cat': [0, -0.1], 'pet-worm': [-0.2, 0.15],
    'pet-bird': [0, 0.25], 'pet-hamster': [0, 0], 'pet-rabbit': [0, 0.25],
    'shift-lock': [0, -0.3], 'kbd-hide': [0, -0.25], 'cloud-sun': [0.45, 0.25], 'cloud-moon': [-0.7, 0.4], thermo: [0, -0.3],
    pet: [0, 0.2],
    'pet-hedgehog': [0, 0.2],
    'pet-tortoise': [0, -0.1]
  };

  // A sky's sign at night: the moon where the day has the sun (as the lock
  // screen draws it). f: a forecast, or a name with night true.
  KOS.sky = function (f, night) {
    var n = typeof f === 'string' ? f : f.icon;
    if (typeof f !== 'string') night = f.isDay === false;
    if (!I[n]) n = 'cloud';
    return night ? { sun: 'moon', 'cloud-sun': 'cloud-moon' }[n] || n : n;
  };

  // The Companion's icon. 'pet' is its name on every page, and only here it becomes a drawing: the
  // animal that was chosen (pet-fox), an egg while it is one (pet-egg), the general one while there is
  // nobody, or no drawing of that animal. Who it is, petaround.js says. What hangs on the screen
  // changes where it hangs: no page is drawn anew for it.
  var KEPT = 'kos.face', who = '';
  try { who = window.localStorage.getItem(KEPT) || ''; } catch (e) { /* asked for a moment later */ }
  KOS.face = {
    of: function (kind) { return kind && I.hasOwnProperty('pet-' + kind) ? 'pet-' + kind : 'pet'; },
    now: function () { return KOS.face.of(who); },
    // kind: an animal, 'egg', or '' for nobody (or nobody to be seen: the Kids profile, a locked app)
    wear: function (kind) {
      var was = KOS.face.now();
      kind = String(kind || '');
      if (kind === who) return false;
      who = kind;
      try { window.localStorage.setItem(KEPT, who); } catch (e) { /* asked for again at the next start */ }
      if (KOS.face.now() === was) return false;
      KOS.drawn(function () {
        var l = document.querySelectorAll('svg[data-face]'), d = document.createElement('div'), i;
        for (i = 0; i < l.length; i++) {
          d.innerHTML = KOS.icon('pet', String(l[i].getAttribute('class')).replace(/^ic ?/, ''));
          l[i].parentNode.replaceChild(d.firstChild, l[i]);
        }
      });
      return true;
    }
  };

  KOS.iconNames = function () { var out = []; for (var k in I) if (I.hasOwnProperty(k)) out.push(k); return out; };
  KOS.icon = function (name, cls) {
    var face = name === 'pet', body, o;
    if (face) name = KOS.face.now();
    body = I[name] || I.dot;
    o = OFF[name];
    if (o) body = '<g transform="translate(' + o[0] + ' ' + o[1] + ')">' + body + '</g>';
    return '<svg class="ic' + (cls ? ' ' + cls : '') + '"' + (face ? ' data-face="1"' : '') + ' viewBox="0 0 24 24" fill="none" stroke="currentColor" ' +
      'stroke-width="2.1" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">' + body + '</svg>';
  };
})(window.KOS);
