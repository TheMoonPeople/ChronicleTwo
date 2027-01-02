#include <algorithm>
#include <array>
#include <string>

#include "mainloop.hpp"
#include "options/rows.hpp"

namespace options {
namespace {

/**
 * Holds one English text and its French, German, Italian and Spanish translations.
 */
struct Translation {
    std::string_view                english; /**< Text the rows are written in. */
    std::array<std::string_view, 4> others;  /**< Translations in the order of the game's language codes. */
};

// clang-format off
constexpr Translation kTranslations[] = {
    // Sections.
    {"Gameplay", {"Jeu", "Spiel", "Gioco", "Juego"}},
    {"Video", {"Vidéo", "Grafik", "Video", "Vídeo"}},
    {"Audio", {"Audio", "Audio", "Audio", "Audio"}},
    {"Interface", {"Interface", "Anzeige", "Interfaccia", "Interfaz"}},
    {"Controls", {"Commandes", "Steuerung", "Comandi", "Controles"}},
    {"Bindings", {"Touches", "Belegung", "Tasti", "Botones"}},
    // Prompts and states.
    {"Change", {"Changer", "Ändern", "Cambia", "Cambiar"}},
    {"Defaults", {"Par défaut", "Standard", "Predefiniti", "Por defecto"}},
    {"Back", {"Retour", "Zurück", "Indietro", "Volver"}},
    {"Rebind", {"Modifier", "Belegen", "Modifica", "Asignar"}},
    {"Restore", {"Rétablir", "Standard", "Ripristina", "Restaurar"}},
    {"Cancel", {"Annuler", "Abbrechen", "Annulla", "Cancelar"}},
    {"Press a key", {"Touche...", "Taste...", "Premi...", "Pulsa..."}},
    {"Press a button", {"Touche...", "Taste...", "Premi...", "Pulsa..."}},
    {"Press the new key or mouse button.", {"Appuie sur la nouvelle touche ou le bouton de souris.", "Neue Taste oder Maustaste drücken.", "Premi il nuovo tasto o pulsante del mouse.", "Pulsa la nueva tecla o botón del ratón."}},
    {"Press the new button, or wait to cancel.", {"Appuie sur la nouvelle touche, ou attends pour annuler.", "Neue Taste drücken oder zum Abbrechen warten.", "Premi il nuovo tasto o aspetta per annullare.", "Pulsa el nuevo botón o espera para cancelar."}},
    {"Could not save. Changes last until you quit.", {"Sauvegarde impossible. Réglages perdus en quittant.", "Speichern fehlgeschlagen. Gilt nur bis zum Beenden.", "Salvataggio fallito. Vale fino alla chiusura.", "No se pudo guardar. Los cambios se perderán al salir."}},
    {"The display could not use that mode.", {"L'écran n'accepte pas ce mode.", "Der Bildschirm unterstützt diesen Modus nicht.", "Lo schermo non supporta questa modalità.", "La pantalla no admite ese modo."}},
    {"Keyboard", {"Clavier", "Tastatur", "Tastiera", "Teclado"}},
    {"Controller", {"Manette", "Controller", "Controller", "Mando"}},
    // Values.
    {"Off", {"Off", "Aus", "Off", "No"}},
    {"None", {"Aucune", "Keine", "Nessuno", "Ninguno"}},
    {"Auto", {"Auto", "Auto", "Auto", "Auto"}},
    {"Original", {"Original", "Original", "Originale", "Original"}},
    {"Windowed", {"Fenêtre", "Fenster", "Finestra", "Ventana"}},
    {"Fullscreen", {"Plein écran", "Vollbild", "Schermo intero", "Pantalla completa"}},
    {"Unlimited", {"Illimité", "Unbegrenzt", "Illimitato", "Sin límite"}},
    {"Custom", {"Perso", "Eigene", "Personale", "Propia"}},
    {"Walk", {"Marcher", "Gehen", "Camminata", "Andar"}},
    {"Vibration", {"Vibration", "Vibration", "Vibrazione", "Vibración"}},
    // Gameplay.
    {"Clock speed", {"Vitesse du temps", "Tagestempo", "Velocità del tempo", "Velocidad del tiempo"}},
    {"Fast makes time pass 50% faster.", {"Rapide : la journée passe une fois et demie plus vite.", "Schnell lässt den Tag eineinhalbmal so schnell vergehen.", "Veloce: il giorno passa una volta e mezza più in fretta.", "Rápido: el día pasa una vez y media más deprisa."}},
    {"Autosave", {"Sauvegarde auto", "Autom. speichern", "Autosalvataggio", "Autoguardado"}},
    {"Saves when you enter a town or dungeon floor.", {"Sauvegarde en arrivant en ville ou à un étage.", "Speichert bei Ankunft in Städten und Ebenen.", "Salva all'arrivo in città o in un piano.", "Guarda al llegar a un pueblo o a un piso."}},
    {"Auto-use event items", {"Objets d'événement auto", "Ereignis-Items autom.", "Oggetti evento auto", "Usar objetos de evento"}},
    {"Uses the requested item when only one is needed.", {"Donne l'objet demandé par un événement.", "Übergibt das Item, das ein Ereignis verlangt.", "Consegna l'oggetto richiesto da un evento.", "Entrega el objeto que pide un evento."}},
    {"Spheda handicap", {"Handicap de spheda", "Spheda-Handicap", "Handicap Spheda", "Hándicap de Esfeda"}},
    {"Adds extra shots to each Spheda hole.", {"Coups ajoutés au par de chaque trou de spheda.", "Zusätzliche Schläge zum Par jeder Spheda-Bahn.", "Colpi aggiunti al par di ogni buca di Spheda.", "Golpes añadidos al par de cada hoyo de Esfeda."}},
    {"Monster list", {"Monstres de l'étage", "Monsterliste", "Mostri del piano", "Monstruos del piso"}},
    {"Press Triangle on floor info to see its monsters.", {"Triangle sur les infos d'un étage liste ses monstres.", "Dreieck in der Ebenen-Info listet die Monster auf.", "Triangolo sulle info di un piano elenca i mostri.", "Triángulo en la información del piso muestra sus monstruos."}},
    {"More monsters", {"Plus de monstres", "Mehr Monster", "Più mostri", "Más monstruos"}},
    {"Allows up to 60 monsters on each new floor.", {"Jusqu'à 60 par étage, dès le prochain.", "Bis zu 60 pro Ebene, ab der nächsten.", "Fino a 60 per piano, a partire dal prossimo.", "Hasta 60 por piso, a partir del próximo."}},
    {"Transformation stats", {"Stats de transformation", "Verwandlungswerte", "Valori trasformazione", "Valores de transformación"}},
    {"Monster forms hit harder and share Monica's defence.", {"Les monstres frappent plus fort, avec la défense de Monica.", "Monsterformen treffen härter und nutzen Monicas Abwehr.", "I mostri colpiscono più forte, con la difesa di Monica.", "Los monstruos pegan más y usan la defensa de Monica."}},
    {"Double badge EXP", {"EXP de badge doublée", "Doppelte Abzeichen-EXP", "EXP distintivo doppia", "EXP doble de insignia"}},
    {"Doubles the EXP earned by the active badge.", {"Le badge utilisé gagne deux fois plus d'absorption.", "Das benutzte Abzeichen absorbiert doppelt.", "Il distintivo in uso assorbe il doppio.", "La insignia en uso absorbe el doble."}},
    {"Shared badge EXP", {"EXP de badge partagée", "Geteilte Abzeichen-EXP", "EXP distintivi condivisa", "EXP de insignias común"}},
    {"Other unlocked badges gain 25% of Monica's EXP.", {"Les autres badges gagnent un quart de l'absorption.", "Andere Abzeichen erhalten ein Viertel der Absorption.", "Gli altri distintivi assorbono un quarto.", "Las otras insignias absorben una cuarta parte."}},
    {"Skip startup logos", {"Passer les logos", "Startlogos überspringen", "Salta loghi iniziali", "Saltar logos de inicio"}},
    {"Goes straight to the title screen.", {"Va directement à l'écran titre.", "Startet direkt mit dem Titelbildschirm.", "Passa subito alla schermata del titolo.", "Va directo a la pantalla de título."}},
    {"Debug mode", {"Mode débogage", "Debug-Modus", "Modalità debug", "Modo depuración"}},
    {"Unlocks the debug menus. Restart to unlock them all.", {"Active les menus de débogage. Relance pour tout activer.", "Schaltet Debug-Menüs frei. Alle erst nach Neustart.", "Sblocca i menu di debug. Riavvia per averli tutti.", "Activa los menús de depuración. Reinicia para verlos todos."}},
    // Video.
    {"Window mode", {"Mode d'affichage", "Fenstermodus", "Modalità finestra", "Modo de ventana"}},
    {"Fullscreen uses the desktop's resolution.", {"Le plein écran utilise la résolution du bureau.", "Vollbild nutzt die Auflösung des Desktops.", "Lo schermo intero usa la risoluzione del desktop.", "La pantalla completa usa la resolución del escritorio."}},
    {"Window size", {"Taille de la fenêtre", "Fenstergröße", "Dimensioni finestra", "Tamaño de ventana"}},
    {"Sets the size of the game window in windowed mode.", {"Taille de la fenêtre. Sans effet en plein écran.", "Größe des Fensters. Ohne Wirkung im Vollbild.", "Dimensione della finestra. Ignorata a schermo intero.", "Tamaño de la ventana. Sin efecto en pantalla completa."}},
    {"V-sync", {"Synchro verticale", "V-sync", "V-sync", "Sincronización vertical"}},
    {"Syncs frames with the display to prevent tearing.", {"Évite les déchirures de l'image.", "Verhindert zerrissene Bilder.", "Evita lo strappo dell'immagine.", "Evita los cortes en la imagen."}},
    {"Frame rate limit", {"Limite d'images", "Bildratenlimit", "Limite fotogrammi", "Límite de fotogramas"}},
    {"Sets the maximum frames per second.", {"Limite les images affichées, pas la vitesse du jeu.", "Begrenzt die Bilder, nicht das Spieltempo.", "Limita i fotogrammi, non la velocità di gioco.", "Limita los fotogramas, no la velocidad del juego."}},
    {"Motion smoothing", {"Interpolation", "Interpolation", "Interpolazione", "Interpolación"}},
    {"Adds frames between game updates for smoother motion.", {"Fluidifie les mouvements entre les images du jeu.", "Glättet Bewegungen zwischen den Spielbildern.", "Rende fluido il movimento tra i fotogrammi.", "Suaviza el movimiento entre los fotogramas."}},
    {"Aspect ratio", {"Format d'image", "Bildformat", "Formato immagine", "Relación de aspecto"}},
    {"Auto fills the window. 4:3 adds bars at the sides.", {"Auto remplit la fenêtre. 4:3 ajoute des bandes.", "Auto füllt das Fenster. 4:3 zeigt Balken am Rand.", "Auto riempie la finestra. 4:3 aggiunge bande ai lati.", "Auto llena la ventana. 4:3 añade bandas a los lados."}},
    {"Render resolution", {"Résolution 3D", "3D-Auflösung", "Risoluzione 3D", "Resolución 3D"}},
    {"Auto matches the display. Lower values reduce GPU load.", {"Auto suit l'écran. Réduire allège la charge graphique.", "Auto folgt dem Bildschirm. Niedriger entlastet die GPU.", "Auto segue lo schermo. Valori bassi alleggeriscono la GPU.", "Auto se ajusta a la pantalla. Baja para aliviar la GPU."}},
    {"Field of view", {"Champ de vision", "Sichtfeld", "Campo visivo", "Campo de visión"}},
    {"Sets how much you can see. The default is 52°.", {"Caméras de marche et de donjon. L'original est 52°.", "Lauf- und Dungeon-Kamera. Das Original ist 52°.", "Telecamere di cammino e dungeon. L'originale è 52°.", "Cámaras al andar y en mazmorras. El original es 52°."}},
    {"Camera distance", {"Distance de caméra", "Kameraabstand", "Distanza telecamera", "Distancia de cámara"}},
    {"Sets how far behind you the camera follows.", {"Recul de la caméra. Les murs la rapprochent toujours.", "Abstand der Kamera. Wände holen sie weiter heran.", "Distanza della telecamera. I muri la avvicinano.", "Distancia de la cámara. Las paredes aún la acercan."}},
    {"Background blur", {"Arrière-plan flou", "Hintergrund verwischen", "Sfoca sfondo", "Desenfocar fondo"}},
    {"Blurs distant objects in dungeons.", {"Floute davantage le lointain dans les donjons.", "Zeichnet die Ferne in Dungeons weicher.", "Sfoca di più lo sfondo nei dungeon.", "Desenfoca más el fondo en las mazmorras."}},
    {"Show FPS", {"Afficher les FPS", "FPS anzeigen", "Mostra FPS", "Mostrar FPS"}},
    {"Shows frames and game updates per second.", {"Affiche la fréquence des images et du jeu.", "Zeigt Bildrate und Spieltempo.", "Mostra la frequenza di immagini e gioco.", "Muestra la velocidad de imagen y del juego."}},
    // Audio.
    {"Master volume", {"Volume général", "Gesamtlautstärke", "Volume generale", "Volumen general"}},
    {"All sound, including music and movies.", {"Tous les sons, musique et vidéos comprises.", "Alle Töne, auch Musik und Filme.", "Tutti i suoni, compresi musica e filmati.", "Todo el sonido, con música y vídeos."}},
    {"Audio output", {"Son", "Klang", "Suono", "Sonido"}},
    {"Mono plays the same sound on both sides.", {"Mono joue le même son des deux côtés.", "Mono spielt auf beiden Seiten denselben Ton.", "Mono riproduce lo stesso suono sui due lati.", "Mono reproduce el mismo sonido en ambos lados."}},
    {"Soundtrack", {"Bande-son", "Soundtrack", "Colonna sonora", "Banda sonora"}},
    {"Custom music starts with the next track.", {"Perso joue tes enregistrements dès le prochain morceau.", "Eigene spielt ab dem nächsten Lied eigene Aufnahmen.", "Personale usa le tue registrazioni dal prossimo brano.", "Propia usa tus grabaciones desde la próxima canción."}},
    {"Controller volume", {"Volume de la manette", "Controller-Lautstärke", "Volume controller", "Volumen del mando"}},
    {"At 0%, DualSense sounds use the main speakers.", {"Haut-parleur DualSense. À 0%, ses sons rejoignent les autres.", "DualSense-Lautsprecher. Bei 0% normale Ausgabe.", "Altoparlante DualSense. Allo 0% i suoni vanno con gli altri.", "Altavoz del DualSense. Al 0% suena con lo demás."}},
    // Interface.
    {"UI scale", {"Taille de l'interface", "Anzeigegröße", "Scala interfaccia", "Escala de interfaz"}},
    {"Size of menus and HUD. This menu stays at 100%.", {"Taille des menus et de l'ATH. Ce menu reste à 100%.", "Größe von Menüs und HUD. Dieses Menü bleibt bei 100%.", "Dimensione di menu e HUD. Questo menu resta al 100%.", "Tamaño de menús y HUD. Este menú sigue al 100%."}},
    {"Button symbols", {"Symboles des touches", "Tastensymbole", "Simboli dei tasti", "Símbolos de botones"}},
    {"PS5 color", {"PS5 couleur", "PS5 farbig", "PS5 a colori", "PS5 en color"}},
    {"Auto follows the device in use.", {"Auto suit l'appareil utilisé.", "Auto folgt dem benutzten Gerät.", "Auto segue il dispositivo in uso.", "Auto sigue el dispositivo en uso."}},
    {"Message speed", {"Vitesse des messages", "Texttempo", "Velocità messaggi", "Velocidad de mensajes"}},
    {"Fast shows each message at once.", {"Rapide affiche chaque message d'un coup.", "Schnell zeigt jede Nachricht sofort ganz.", "Veloce mostra subito ogni messaggio.", "Rápido muestra cada mensaje de golpe."}},
    {"Captions", {"Sous-titres", "Untertitel", "Sottotitoli", "Subtítulos"}},
    {"Shows subtitles during cutscenes.", {"Affiche les sous-titres des événements.", "Zeigt Untertitel in Ereignissen.", "Mostra i sottotitoli negli eventi.", "Muestra subtítulos en los eventos."}},
    {"Dungeon map", {"Carte du donjon", "Dungeon-Karte", "Mappa del dungeon", "Mapa de mazmorra"}},
    {"1 hides the map, 2 shows a small map and 3 a large one.", {"1 : aucune, 2 : petite, 3 : grande.", "1 aus, 2 klein, 3 groß.", "1 no, 2 piccola, 3 grande.", "1 no, 2 pequeño, 3 grande."}},
    {"Damage numbers", {"Points de dégâts", "Schadenspunkte", "Punti danno", "Puntos de daño"}},
    {"Shows how much damage each hit deals.", {"Affiche les dégâts de chaque coup.", "Zeigt den Schaden jedes Treffers.", "Mostra i danni di ogni colpo.", "Muestra el daño de cada golpe."}},
    {"Enemy HP", {"PS des ennemis", "Gegner-GP", "Salute dei nemici", "PS de enemigos"}},
    {"Shows enemies' life and anger in dungeons.", {"Affiche la vie et la colère des ennemis en donjon.", "Zeigt Energie und Wut der Gegner in Dungeons.", "Mostra vita e ira dei nemici nei dungeon.", "Muestra la vida y la ira de los enemigos."}},
    {"Monster names", {"Noms des monstres", "Monsternamen", "Nomi dei mostri", "Nombres de monstruos"}},
    {"Shows enemies' names in dungeons.", {"Affiche le nom des ennemis dans les donjons.", "Zeigt die Namen der Gegner in Dungeons.", "Mostra i nomi dei nemici nei dungeon.", "Muestra los nombres de los enemigos en mazmorras."}},
    {"Remember selection", {"Mémoire du curseur", "Zeiger merken", "Memoria cursore", "Memoria del cursor"}},
    {"Menus reopen where you left them.", {"Les menus se rouvrent où tu les as laissés.", "Menüs öffnen sich an der letzten Stelle.", "I menu si riaprono dove li hai lasciati.", "Los menús se abren donde los dejaste."}},
    {"Language", {"Langue", "Sprache", "Lingua", "Idioma"}},
    {"Auto follows your system. Applies at the title screen.", {"Auto suit ton système. Appliqué à l'écran titre.", "Auto folgt dem System. Gilt ab dem Titelbildschirm.", "Auto segue il sistema. Si applica al titolo.", "Auto sigue tu sistema. Se aplica en el título."}},
    {"English", {"Anglais", "Englisch", "Inglese", "Inglés"}},
    {"French", {"Français", "Französisch", "Francese", "Francés"}},
    {"German", {"Allemand", "Deutsch", "Tedesco", "Alemán"}},
    {"Italian", {"Italien", "Italienisch", "Italiano", "Italiano"}},
    {"Spanish", {"Espagnol", "Spanisch", "Spagnolo", "Español"}},
    // Controls.
    {"Mouse sensitivity", {"Sensibilité souris", "Mausempfindlichkeit", "Sensibilità mouse", "Sensibilidad del ratón"}},
    {"How far the camera turns with the mouse.", {"Rotation de la caméra avec la souris.", "Wie weit sich die Kamera mit der Maus dreht.", "Quanto gira la telecamera con il mouse.", "Cuánto gira la cámara con el ratón."}},
    {"Invert mouse Y", {"Inverser souris Y", "Maus Y umkehren", "Inverti mouse Y", "Invertir ratón Y"}},
    {"Reverses up and down when moving the mouse.", {"Inverse haut et bas avec la souris.", "Vertauscht oben und unten bei der Maus.", "Scambia alto e basso con il mouse.", "Cambia arriba y abajo con el ratón."}},
    {"Mouse wheel zoom", {"Zoom à la molette", "Mausrad-Zoom", "Zoom con la rotella", "Zoom con la rueda"}},
    {"Scroll to zoom in or out while walking.", {"La molette déplace la caméra en marchant.", "Das Mausrad bewegt beim Laufen die Kamera.", "La rotella muove la telecamera camminando.", "La rueda mueve la cámara al andar."}},
    {"Capture mouse", {"Capturer la souris", "Maus einfangen", "Cattura mouse", "Capturar ratón"}},
    {"Keeps the pointer inside the game.", {"Garde le pointeur dans le jeu.", "Hält den Zeiger im Spiel.", "Tiene il puntatore dentro il gioco.", "Mantiene el puntero dentro del juego."}},
    {"Stick sensitivity", {"Sensibilité des sticks", "Stick-Empfindlichkeit", "Sensibilità levette", "Sensibilidad de sticks"}},
    {"Adjusts how much the sticks respond to movement.", {"Réponse des sticks de la manette.", "Ansprechen der Controller-Sticks.", "Risposta delle levette del controller.", "Respuesta de los sticks del mando."}},
    {"Invert camera X", {"Inverser caméra X", "Kamera X umkehren", "Inverti telecamera X", "Invertir cámara X"}},
    {"Reverses left and right on the camera stick.", {"Inverse gauche et droite quand la manette tourne la caméra.", "Vertauscht links und rechts beim Drehen per Controller.", "Scambia sinistra e destra girando la telecamera.", "Cambia izquierda y derecha al girar la cámara."}},
    {"Invert camera Y", {"Inverser caméra Y", "Kamera Y umkehren", "Inverti telecamera Y", "Invertir cámara Y"}},
    {"Swaps up and down on the right stick.", {"Inverse haut et bas sur le stick droit.", "Vertauscht oben und unten am rechten Stick.", "Scambia alto e basso sulla levetta destra.", "Cambia arriba y abajo en el stick derecho."}},
    {"Invert first-person Y", {"Inverser vue subjective Y", "Ego-Ansicht Y umkehren", "Inverti prima persona Y", "Invertir primera persona Y"}},
    {"Reverses up and down in first-person view.", {"Inverse haut et bas en vue à la première personne.", "Vertauscht oben und unten in der Ego-Ansicht.", "Scambia alto e basso nella visuale in prima persona.", "Cambia arriba y abajo en la primera persona."}},
    {"Lets the controller vibrate.", {"Fait vibrer la manette.", "Lässt den Controller vibrieren.", "Fa vibrare il controller.", "Hace vibrar el mando."}},
    {"Haptics strength", {"Force haptique", "Haptik-Stärke", "Intensità feedback", "Fuerza háptica"}},
    {"Strength of the DualSense haptics.", {"Force du retour haptique DualSense.", "Stärke der DualSense-Haptik.", "Intensità del feedback DualSense.", "Fuerza de la háptica del DualSense."}},
    // Bindings.
    {"Select a binding and confirm to change it.", {"Choisissez une touche et validez pour la modifier.", "Belegung auswählen und zum Ändern bestätigen.", "Scegli un comando e conferma per cambiarlo.", "Elige un control y confirma para cambiarlo."}},
    {"Cross", {"Croix", "Kreuz", "Croce", "Cruz"}},
    {"Circle", {"Rond", "Kreis", "Cerchio", "Círculo"}},
    {"Square", {"Carré", "Quadrat", "Quadrato", "Cuadrado"}},
    {"Triangle", {"Triangle", "Dreieck", "Triangolo", "Triángulo"}},
    {"D-pad up", {"Croix haut", "D-Pad hoch", "Croce su", "Cruceta arriba"}},
    {"D-pad down", {"Croix bas", "D-Pad runter", "Croce giù", "Cruceta abajo"}},
    {"D-pad left", {"Croix gauche", "D-Pad links", "Croce sinistra", "Cruceta izq."}},
    {"D-pad right", {"Croix droite", "D-Pad rechts", "Croce destra", "Cruceta der."}},
    {"Move left", {"Aller à gauche", "Nach links", "Vai a sinistra", "Ir a la izq."}},
    {"Move right", {"Aller à droite", "Nach rechts", "Vai a destra", "Ir a la der."}},
    {"Move forward", {"Avancer", "Vorwärts", "Avanti", "Avanzar"}},
    {"Move back", {"Reculer", "Rückwärts", "Indietro", "Retroceder"}},
    {"Look left", {"Regarder à gauche", "Blick links", "Guarda a sinistra", "Mirar a la izq."}},
    {"Look right", {"Regarder à droite", "Blick rechts", "Guarda a destra", "Mirar a la der."}},
    {"Look up", {"Regarder en haut", "Blick hoch", "Guarda su", "Mirar arriba"}},
    {"Look down", {"Regarder en bas", "Blick runter", "Guarda giù", "Mirar abajo"}},
    {"Reset zoom", {"Réinit. zoom", "Zoom zurücksetzen", "Azzera zoom", "Restablecer zoom"}},
    {"Gyro hold", {"Maintien gyro", "Gyro halten", "Tieni gyro", "Mantener giro"}},
    {"Quick loadout", {"Équip. rapide", "Schnellausrüstung", "Equip. rapido", "Equipo rápido"}},
};
// clang-format on

} // namespace

std::string_view Translate(std::string_view english) {
    if (LanguageCode < LANG_FRENCH || LanguageCode > LANG_SPANISH) {
        return english;
    }
    const auto *const found = std::ranges::find(kTranslations, english, &Translation::english);
    return found == std::end(kTranslations) ? english : found->others[LanguageCode - LANG_FRENCH];
}

std::string FontText(std::string_view utf8) {
    std::string text;
    for (std::size_t i = 0; i < utf8.size(); ++i) {
        const unsigned lead = static_cast<unsigned char>(utf8[i]);
        if (lead < 0x80 || i + 1 == utf8.size()) {
            text += utf8[i];
            continue;
        }
        const unsigned code = ((lead & 0x1Fu) << 6) | (static_cast<unsigned char>(utf8[++i]) & 0x3Fu);
        // English text is Shift-JIS, which has the degree sign as a full-width character.
        if (LanguageCode <= LANG_ENGLISH) {
            text += code == 0xB0 ? "\x81\x8B" : "?";
        } else {
            text += static_cast<char>(code);
        }
    }
    return text;
}

} // namespace options
