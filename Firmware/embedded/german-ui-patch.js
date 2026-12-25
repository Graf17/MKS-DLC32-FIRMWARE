(function () {
    var translations = {
        About: "Info",
        "Axis Feedrate value must be at least 1 mm/min!": "Achs-Vorschub mindestens 1 mm/min!",
        "Click Send button to view the frame": "Mit „Senden“ Rahmen anzeigen.",
        "Connection error": "Verbindungsfehler",
        "Connection lost for more than 20s": "Verbindung seit über 20 s unterbrochen",
        Control: "Steuerung",
        "Disconnection requested": "Verbindung trennen",
        "Distance value must be at least 0.1 mm!": "Abstand mindestens 0,1 mm!",
        "Download Error, please try again later": "Download fehlgeschlagen. Später erneut versuchen.",
        "Error : ": "Fehler: ",
        "Feedrate value must be at least 10 mm/s!": "Vorschub mindestens 10 mm/s!",
        Finish: "Abgeschlossen",
        "File is reading, please wait a minute.": "Datei wird geladen. Bitte warten.",
        Language: "Sprache",
        "No connection": "Keine Verbindung",
        "Only alphanumeric chars separated by ; for extensions filters": "Endungen mit „;“ trennen; nur Buchstaben und Ziffern.",
        "Please confirm": "Bitte bestätigen.",
        "Please confirm disconnection.": "Trennen bestätigen?",
        "Please select file first": "Bitte zuerst eine Datei wählen.",
        "Please select NC or GCODE file.": "Bitte eine NC- oder G-Code-Datei wählen.",
        "Probe failed !": "Tastermessung fehlgeschlagen!",
        "Reading...": "Datei wird gelesen …",
        Ready: "Bereit",
        "Save preferences failed!": "Einstellungen konnten nicht gespeichert werden.",
        "SD File": "SD-Karte",
        Settings: "Einstellungen",
        "Status: Alarm": "Status: Alarm",
        "Status: Hold": "Status: Angehalten",
        "Status: IDLE": "Status: Bereit",
        "Status: Running": "Status: Läuft",
        "Upload failed : ": "Upload fehlgeschlagen: ",
        "Upload is ongoing, please wait and retry.": "Upload läuft. Bitte warten und erneut versuchen.",
        "Value ": "Wert ",
        "Value must be between 0 degrees and 999 degrees !": "Wert muss zwischen 0° und 999° liegen!",
        "Value of maximum probe travel must be between 1 mm and 9999 mm !": "Tastweg muss zwischen 1 und 9999 mm liegen!",
        "Value of probe feedrate must be between 1 mm/min and 9999 mm/min !": "Taster-Vorschub muss zwischen 1 und 9999 mm/min liegen!",
        "Value of probe touch plate thickness must be between 0 mm and 9999 mm !": "Tasterplattenstärke muss zwischen 0 und 9999 mm liegen!",
        Warning: "Hinweis",
        "WebUI version": "Web-UI-Version"
    };

    Object.keys(translations).forEach(function (key) {
        germantrans[key] = translations[key];
    });

    var languageButtons = document.getElementById("languagebtns");
    if (languageButtons && !document.getElementById("lanbtnde")) {
        var germanButton = document.createElement("button");
        germanButton.type = "button";
        germanButton.className = "lanbtn";
        germanButton.id = "lanbtnde";
        germanButton.textContent = "Deutsch";
        germanButton.setAttribute(
            "onclick",
            "setLanguage(event, 'lanbtnde', 'languagebtns', 'de')"
        );
        languageButtons.appendChild(germanButton);
    }

    var englishButton = document.getElementById("lanbtnen");
    if (englishButton) {
        englishButton.setAttribute(
            "onclick",
            "setLanguage(event, 'lanbtnen', 'languagebtns', 'en')"
        );
    }

    var originalTranslateText = translate_text;
    translate_text = function (selectedLanguage) {
        originalTranslateText(selectedLanguage);
        document.documentElement.lang =
            selectedLanguage === "zh_CN" ? "zh-CN" : selectedLanguage;
    };

    autoLanguage = function () {
        var selectedLanguage = get_localdata(LAN_KEY) || "en";
        var languageIsSupported = false;
        var buttons = document.getElementsByClassName("lanbtn");

        for (var i = 0; i < language_list.length; i++) {
            if (language_list[i][0] === selectedLanguage) {
                languageIsSupported = true;
                break;
            }
        }
        if (!languageIsSupported) {
            selectedLanguage = "en";
        }

        for (var j = 0; j < buttons.length; j++) {
            if (buttons[j].parentNode.id === "languagebtns") {
                buttons[j].className = buttons[j].className.replace(" active", "");
            }
        }

        var activeButton = {
            de: "lanbtnde",
            en: "lanbtnen",
            zh_CN: "lanbtnzh"
        }[selectedLanguage];
        if (activeButton && document.getElementById(activeButton)) {
            document.getElementById(activeButton).className += " active";
        }

        translate_text(selectedLanguage);
        store_localdata(LAN_KEY, selectedLanguage);
    };

    var style = document.createElement("style");
    style.textContent =
        "#languagebtns{display:flex;flex-wrap:wrap;justify-content:center;gap:4px}" +
        "#languagebtns .lanbtn{box-sizing:border-box;flex:1 1 150px;width:auto;" +
        "max-width:200px;min-width:132px;margin:4px;font-size:20px}";
    document.head.appendChild(style);
})();
