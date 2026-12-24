# Genera lingue.h e il carattere: testi in CP437, con ã e õ aggiunte in due posti liberi (cornici).
import sys
L=['it','en','fr','de','es','pt','nl']
NOMI=dict(it='Italiano',en='English',fr='Français',de='Deutsch',es='Español',pt='Português',nl='Nederlands')
T={}
def t(k,*v):
    assert len(v)==7,(k,len(v)); T[k]=v
t('TITOLO','ALWAYS ONLINE - installatore 0.7.0','ALWAYS ONLINE - installer 0.7.0','ALWAYS ONLINE - installateur 0.7.0','ALWAYS ONLINE - Installationsprogramm 0.7.0','ALWAYS ONLINE - instalador 0.7.0','ALWAYS ONLINE - instalador 0.7.0','ALWAYS ONLINE - installatieprogramma 0.7.0')
t('SD','Modulo sulla SD:','Module on the SD card:','Module sur la carte SD :','Modul auf der SD-Karte:','Módulo en la tarjeta SD:','Módulo no cartão SD:','Module op de SD-kaart:')
t('INSTALLATO','installato','installed','installé','installiert','instalado','instalado','geïnstalleerd')
t('ASSENTE','non installato','not installed','non installé','nicht installiert','no instalado','não instalado','niet geïnstalleerd')
t('INCOMPLETO','incompleto','incomplete','incomplet','unvollständig','incompleto','incompleto','onvolledig')
t('DIVERSO','da aggiornare: premi A','update available: press A','à mettre à jour : appuyez sur A','Update verfügbar: A drücken','por actualizar: pulsa A','por atualizar: prima A','update beschikbaar: druk op A')
t('RIMOZIONE','Disinstallazione:','Uninstalling:','Désinstallation :','Deinstallation:','Desinstalación:','Desinstalação:','Verwijderen:')
t('PROTETTA','protetta dal PIN','protected by the PIN','protégée par le code PIN','durch die PIN geschützt','protegida con el PIN','protegida pelo PIN','beveiligd met de pincode')
t('LIBERA','libera, senza PIN','open to anyone, no PIN','libre, sans code PIN','frei, ohne PIN','libre, sin PIN','livre, sem PIN','vrij, zonder pincode')
t('ATTIVO','Attivo adesso:','Running now:','Actif maintenant :','Jetzt aktiv:','Activo ahora:','Ativo agora:','Nu actief:')
t('SI','sì','yes','oui','ja','sí','sim','ja')
t('NO','no','no','non','nein','no','não','nee')
t('VOLTE','Modalità aereo annullata dall\'avvio:','Airplane mode undone since startup:','Mode avion annulé depuis le démarrage :','Flugmodus seit dem Start aufgehoben:','Modo avión anulado desde el inicio:','Modo de voo anulado desde o arranque:','Vliegtuigstand ongedaan gemaakt sinds start:')
t('PAUSA','In pausa. Per riprendere cancella config/always-online/pause.txt','Paused. To resume, delete config/always-online/pause.txt','En pause. Pour reprendre, supprimez config/always-online/pause.txt','Pausiert. Zum Fortsetzen config/always-online/pause.txt löschen','En pausa. Para reanudar, borra config/always-online/pause.txt','Em pausa. Para retomar, apague config/always-online/pause.txt','Gepauzeerd. Verwijder config/always-online/pause.txt om te hervatten')
t('AGENTE1','Agente Boréale non trovato.','Boréale agent not found.','Agent Boréale introuvable.','Boréale-Agent nicht gefunden.','No se encuentra el agente Boréale.','Agente Boréale não encontrado.','Boréale-agent niet gevonden.')
t('AGENTE2','Se usi il pannello su questa console, reinstallalo da PlayGuard:','If you use the panel with this console, reinstall it from PlayGuard:','Si vous utilisez le panneau avec cette console, réinstallez-le :','Falls du das Panel mit dieser Konsole nutzt, installiere ihn neu:','Si usas el panel con esta consola, reinstálalo desde PlayGuard:','Se usa o painel com esta consola, reinstale-o no PlayGuard:','Gebruik je het paneel met deze console, installeer hem dan opnieuw:')
t('AGENTE3','PlayGuard > Accesso remoto','PlayGuard > Remote access','PlayGuard > Accès à distance','PlayGuard > Fernzugriff','PlayGuard > Acceso remoto','PlayGuard > Acesso remoto','PlayGuard > Toegang op afstand')
t('ERRORE','Errore:','Error:','Erreur :','Fehler:','Error:','Erro:','Fout:')
t('TOGLI_Q','Disinstallare il modulo?','Uninstall the module?','Désinstaller le module ?','Modul deinstallieren?','¿Desinstalar el módulo?','Desinstalar o módulo?','Module verwijderen?')
t('TOGLI_INFO','Dopo il riavvio la modalità aereo non verrà più annullata.','After the restart, airplane mode will no longer be undone.','Après le redémarrage, le mode avion ne sera plus annulé.','Nach dem Neustart wird der Flugmodus nicht mehr aufgehoben.','Tras reiniciar, el modo avión ya no se anulará.','Depois de reiniciar, o modo de voo deixa de ser anulado.','Na het herstarten wordt de vliegtuigstand niet meer ongedaan gemaakt.')
t('TOGLI_PIN','Ti verrà chiesto il PIN del controllo parentale.','You will be asked for the parental controls PIN.','Le code PIN du contrôle parental vous sera demandé.','Du wirst nach der PIN der Altersbeschränkungen gefragt.','Se te pedirá el PIN del control parental.','Ser-lhe-á pedido o PIN do controlo parental.','Je wordt om de pincode van het ouderlijk toezicht gevraagd.')
t('X_SI','Sì, disinstalla','Yes, uninstall','Oui, désinstaller','Ja, deinstallieren','Sí, desinstalar','Sim, desinstalar','Ja, verwijderen')
t('ANNULLA','Annulla','Cancel','Annuler','Abbrechen','Cancelar','Cancelar','Annuleren')
t('PROT_Q1','Vuoi proteggere la disinstallazione con il PIN del controllo parentale?','Protect uninstalling with the parental controls PIN?','Protéger la désinstallation avec le code PIN du contrôle parental ?','Deinstallation mit der PIN der Altersbeschränkungen schützen?','¿Proteger la desinstalación con el PIN del control parental?','Proteger a desinstalação com o PIN do controlo parental?','Verwijderen beveiligen met de pincode van het ouderlijk toezicht?')
t('PROT_SI','Sì, chiedi il PIN per disinstallare','Yes, ask for the PIN to uninstall','Oui, demander le code PIN pour désinstaller','Ja, zum Deinstallieren nach der PIN fragen','Sí, pedir el PIN para desinstalar','Sim, pedir o PIN para desinstalar','Ja, om de pincode vragen bij verwijderen')
t('PROT_NO','No, lasciala libera (per esempio per fare prove)','No, leave it open (for testing, for example)','Non, la laisser libre (pour des essais, par exemple)','Nein, frei lassen (zum Beispiel zum Testen)','No, dejarla libre (por ejemplo, para hacer pruebas)','Não, deixar livre (por exemplo, para testes)','Nee, vrij laten (bijvoorbeeld om te testen)')
t('TOLTO','Modulo disinstallato.','Module uninstalled.','Module désinstallé.','Modul deinstalliert.','Módulo desinstalado.','Módulo desinstalado.','Module verwijderd.')
t('TOLTO_ATTIVO','Resta attivo fino al riavvio.','It keeps running until the restart.','Il reste actif jusqu\'au redémarrage.','Es bleibt bis zum Neustart aktiv.','Sigue activo hasta que reinicies.','Continua ativo até reiniciar.','Hij blijft actief tot het herstarten.')
t('TOLTO_FINE','Non serve altro.','Nothing else to do.','Rien d\'autre à faire.','Sonst ist nichts zu tun.','No hace falta nada más.','Não é preciso mais nada.','Verder hoeft er niets.')
t('RIAVVIA','Riavvia adesso (chiudi prima i giochi aperti)','Restart now (close any open game first)','Redémarrer maintenant (fermez d\'abord les jeux ouverts)','Jetzt neu starten (vorher offene Spiele beenden)','Reiniciar ahora (cierra antes los juegos abiertos)','Reiniciar agora (feche primeiro os jogos abertos)','Nu herstarten (sluit eerst geopende games)')
t('PIU_TARDI','Esci e riavvia più tardi','Exit and restart later','Quitter et redémarrer plus tard','Beenden und später neu starten','Salir y reiniciar más tarde','Sair e reiniciar mais tarde','Afsluiten en later herstarten')
t('ESCI','Esci','Exit','Quitter','Beenden','Salir','Sair','Afsluiten')
t('FATTO','Installazione completata e verificata.','Installation completed and verified.','Installation terminée et vérifiée.','Installation abgeschlossen und geprüft.','Instalación completada y verificada.','Instalação concluída e verificada.','Installatie voltooid en gecontroleerd.')
t('FATTO2','Serve un riavvio per attivare il modulo.','A restart is needed to start the module.','Un redémarrage est nécessaire pour activer le module.','Zum Aktivieren des Moduls ist ein Neustart nötig.','Hay que reiniciar para activar el módulo.','É preciso reiniciar para ativar o módulo.','Herstarten is nodig om de module te activeren.')
t('INSTALLA','Installa','Install','Installer','Installieren','Instalar','Instalar','Installeren')
t('REINSTALLA','Reinstalla','Reinstall','Réinstaller','Neu installieren','Reinstalar','Reinstalar','Opnieuw installeren')
t('AGGIORNA','Aggiorna','Update','Mettre à jour','Aktualisieren','Actualizar','Atualizar','Bijwerken')
t('RIAVVIA_ATT','Riavvia la console per attivare il modulo','Restart the console to start the module','Redémarrer la console pour activer le module','Konsole neu starten, um das Modul zu aktivieren','Reiniciar la consola para activar el módulo','Reiniciar a consola para ativar o módulo','Console herstarten om de module te activeren')
t('DISINSTALLA','Disinstalla','Uninstall','Désinstaller','Deinstallieren','Desinstalar','Desinstalar','Verwijderen')
t('LINGUA','Lingua:','Language:','Langue :','Sprache:','Idioma:','Idioma:','Taal:')
t('IN_CORSO','Installazione in corso...','Installing...','Installation en cours...','Wird installiert...','Instalando...','A instalar...','Bezig met installeren...')
t('RIAVVIO','Riavvio...','Restarting...','Redémarrage...','Neustart...','Reiniciando...','A reiniciar...','Herstarten...')
# BT Switch, componente facoltativo
t('BT_NOME',*['BT Switch:']*7)
t('BT_ASSENTE','non installato (facoltativo)','not installed (optional)','non installé (facultatif)','nicht installiert (optional)','no instalado (opcional)','não instalado (opcional)','niet geïnstalleerd (optioneel)')
t('BT_VECCHIO','versione diversa','different version','version différente','andere Version','versión distinta','versão diferente','andere versie')
t('BT_APRI','BT Switch: spegnere solo il Bluetooth (facoltativo)','BT Switch: turn off Bluetooth only (optional)','BT Switch : couper seulement le Bluetooth (facultatif)','BT Switch: nur Bluetooth ausschalten (optional)','BT Switch: apagar solo el Bluetooth (opcional)','BT Switch: desligar só o Bluetooth (opcional)','BT Switch: alleen bluetooth uitzetten (optioneel)')
t('BT_TITOLO','BT SWITCH - componente facoltativo','BT SWITCH - optional component','BT SWITCH - composant facultatif','BT SWITCH - optionale Komponente','BT SWITCH - componente opcional','BT SWITCH - componente opcional','BT SWITCH - optioneel onderdeel')
t('BT_SD','Sulla SD:','On the SD card:','Sur la carte SD :','Auf der SD-Karte:','En la tarjeta SD:','No cartão SD:','Op de SD-kaart:')
t('BT_1','Overlay per Ultrahand: spegne e riaccende solo il Bluetooth, così non si','Ultrahand overlay that turns only Bluetooth off and on, so unwanted','Overlay Ultrahand : coupe et rallume seulement le Bluetooth, pour éviter','Ultrahand-Overlay: schaltet nur Bluetooth aus und ein, damit sich keine','Overlay para Ultrahand: apaga y enciende solo el Bluetooth, para que no','Overlay para Ultrahand: desliga e liga só o Bluetooth, para que não se','Ultrahand-overlay: zet alleen bluetooth uit en aan, zodat ongewenste')
t('BT_2','collegano controller indesiderati. Il Wi-Fi resta connesso.','controllers do not connect. Wi-Fi stays connected.','les manettes indésirables. Le Wi-Fi reste connecté.','unerwünschten Controller verbinden. Das WLAN bleibt verbunden.','se conecten mandos no deseados. El Wi-Fi sigue conectado.','liguem comandos indesejados. O Wi-Fi continua ligado.','controllers geen verbinding maken. Wifi blijft verbonden.')
t('BT_3','Col Bluetooth spento si scollegano tutti i controller e le cuffie senza','With Bluetooth off, all wireless controllers and headphones disconnect.','Sans Bluetooth, manettes et casques sans fil se déconnectent tous.','Ohne Bluetooth trennen sich alle kabellosen Controller und Kopfhörer.','Sin Bluetooth se desconectan todos los mandos y auriculares inalámbricos.','Sem Bluetooth, todos os comandos e auscultadores sem fios desligam-se.','Zonder bluetooth valt elke draadloze controller en koptelefoon weg.')
t('BT_4','fili. Per riaccenderlo usa i Joy-Con agganciati o lo schermo touch.','To turn it on again, use attached Joy-Con or the touch screen.','Pour le rallumer, utilisez les Joy-Con attachés ou l\'écran tactile.','Zum Einschalten angesteckte Joy-Con oder den Touchscreen verwenden.','Para encenderlo, usa los Joy-Con acoplados o la pantalla táctil.','Para o ligar, use os Joy-Con acoplados ou o ecrã tátil.','Zet het weer aan met bevestigde Joy-Con of het touchscreen.')
t('BT_5','Come si usa: apri Ultrahand, scegli BT Switch, premi A su "Bluetooth".','How to use it: open Ultrahand, choose BT Switch, press A on "Bluetooth".','Utilisation : ouvrez Ultrahand > BT Switch, puis A sur "Bluetooth".','So geht es: Ultrahand öffnen, BT Switch wählen, A auf "Bluetooth".','Cómo se usa: abre Ultrahand, elige BT Switch, pulsa A en "Bluetooth".','Como usar: abra o Ultrahand, escolha BT Switch, prima A em "Bluetooth".','Gebruik: open Ultrahand, kies BT Switch, druk op A bij "Bluetooth".')
t('BT_6','Non chiede il PIN: può usarlo chiunque apra Ultrahand.','It does not ask for the PIN: anyone who opens Ultrahand can use it.','Aucun code PIN : toute personne ouvrant Ultrahand peut l\'utiliser.','Keine PIN-Abfrage: Wer Ultrahand öffnet, kann es benutzen.','No pide el PIN: puede usarlo cualquiera que abra Ultrahand.','Não pede o PIN: qualquer pessoa que abra o Ultrahand pode usá-lo.','Vraagt geen pincode: iedereen die Ultrahand opent kan het gebruiken.')
t('BT_MENU','Ultrahand o nx-ovlloader non trovato: serve per aprire l\'overlay.','Ultrahand or nx-ovlloader not found: needed to open the overlay.','Ultrahand ou nx-ovlloader introuvable : requis pour ouvrir l\'overlay.','Ultrahand oder nx-ovlloader fehlt: zum Öffnen des Overlays nötig.','Falta Ultrahand o nx-ovlloader: hace falta para abrir el overlay.','Falta o Ultrahand ou o nx-ovlloader: é preciso para abrir o overlay.','Ultrahand of nx-ovlloader ontbreekt: nodig om de overlay te openen.')
t('BT_PRIMA','Aggiorna anche Always Online, o riaccenderà il Bluetooth.','Update Always Online too, or it will turn Bluetooth back on.','Mettez aussi à jour Always Online, sinon il rallumera le Bluetooth.','Auch Always Online aktualisieren, sonst schaltet es Bluetooth wieder ein.','Actualiza también Always Online o volverá a encender el Bluetooth.','Atualize também o Always Online ou ele volta a ligar o Bluetooth.','Werk ook Always Online bij, anders zet het bluetooth weer aan.')
t('BT_FATTO','Installato e verificato. Non serve riavviare.','Installed and verified. No restart needed.','Installé et vérifié. Aucun redémarrage nécessaire.','Installiert und geprüft. Kein Neustart nötig.','Instalado y verificado. No hace falta reiniciar.','Instalado e verificado. Não é preciso reiniciar.','Geïnstalleerd en gecontroleerd. Herstarten is niet nodig.')
t('BT_TOLTO','BT Switch disinstallato.','BT Switch uninstalled.','BT Switch désinstallé.','BT Switch deinstalliert.','BT Switch desinstalado.','BT Switch desinstalado.','BT Switch verwijderd.')
t('INDIETRO','Indietro','Back','Retour','Zurück','Atrás','Voltar','Terug')
t('E_BT_SPENTO','riaccendi prima il Bluetooth da BT Switch, poi disinstallalo','turn Bluetooth on in BT Switch first, then uninstall it','rallumez d\'abord le Bluetooth dans BT Switch, puis désinstallez','erst Bluetooth in BT Switch einschalten, dann deinstallieren','enciende antes el Bluetooth en BT Switch y luego desinstálalo','ligue primeiro o Bluetooth no BT Switch e depois desinstale','zet eerst bluetooth aan in BT Switch en verwijder het daarna')
# errori: @ viene sostituito dal dettaglio (percorso o codice)
t('E_AMS','cartella atmosphere non trovata sulla SD','atmosphere folder not found on the SD card','dossier atmosphere introuvable sur la carte SD','Ordner atmosphere auf der SD-Karte nicht gefunden','no se encuentra la carpeta atmosphere en la SD','pasta atmosphere não encontrada no cartão SD','map atmosphere niet gevonden op de SD-kaart')
t('E_CREA','non riesco a creare @','cannot create @','impossible de créer @','@ kann nicht erstellt werden','no se puede crear @','não é possível criar @','kan @ niet maken')
t('E_SCRIVI','non riesco a scrivere @','cannot write @','impossible d\'écrire @','@ kann nicht geschrieben werden','no se puede escribir @','não é possível escrever @','kan @ niet schrijven')
t('E_CANCELLA','non riesco a cancellare @','cannot delete @','impossible de supprimer @','@ kann nicht gelöscht werden','no se puede borrar @','não é possível apagar @','kan @ niet verwijderen')
t('E_PROTEGGI','installato, ma la protezione con PIN non è stata salvata','installed, but the PIN protection was not saved','installé, mais la protection par code PIN n\'est pas enregistrée','installiert, aber der PIN-Schutz wurde nicht gespeichert','instalado, pero no se guardó la protección con PIN','instalado, mas a proteção com PIN não foi guardada','geïnstalleerd, maar de pincodebeveiliging is niet opgeslagen')
t('E_PIN_NO','PIN non confermato, modulo non toccato (@)','PIN not confirmed, module left as it is (@)','code PIN non confirmé, module inchangé (@)','PIN nicht bestätigt, Modul unverändert (@)','PIN no confirmado, módulo sin cambios (@)','PIN não confirmado, módulo inalterado (@)','pincode niet bevestigd, module ongewijzigd (@)')
t('E_PIN_ERR','controllo del PIN non riuscito, modulo non toccato (@)','PIN check failed, module left as it is (@)','échec de la vérification du code PIN, module inchangé (@)','PIN-Prüfung fehlgeschlagen, Modul unverändert (@)','no se pudo comprobar el PIN, módulo sin cambios (@)','falha ao verificar o PIN, módulo inalterado (@)','controle van de pincode mislukt, module ongewijzigd (@)')
t('E_RIAVVIO','riavvio non riuscito (@): tieni premuto il tasto di accensione','restart failed (@): hold down the power button','échec du redémarrage (@) : maintenez le bouton POWER','Neustart fehlgeschlagen (@): POWER-Knopf gedrückt halten','no se pudo reiniciar (@): mantén pulsado el botón POWER','falha ao reiniciar (@): mantenha premido o botão POWER','herstarten mislukt (@): houd de POWER-knop ingedrukt')
X={'ã':0xB0,'õ':0xB1}
def enc(s):
    b=bytes(X[c] if c in X else c.encode('cp437')[0] for c in s); return b
def cs(s):
    o='';
    for b in enc(s):
        o+= chr(b) if 32<=b<127 and b not in(34,92) else '\\%03o'%b
    return '"%s"'%o
for k,v in T.items():
    for l,s in zip(L,v):
        extra=60 if k in() else (24 if '@' in s else 0)
        lim=74
        assert len(s)<=lim and not('@' in s and not k.startswith('E_')),(k,l,len(s))
        assert ('@' in s)==('@' in v[0]),(k,l)
with open('lingue.h','w') as f:
    f.write('// Generato da lingue.py: non modificare a mano\n#pragma once\nenum { '+', '.join('L_'+l.upper() for l in L)+', N_LINGUE };\n')
    f.write('enum { '+', '.join('T_'+k for k in T)+', N_TESTI };\n')
    f.write('static const char* const k_codici[N_LINGUE] = { '+', '.join('"%s"'%l for l in L)+' };\nstatic const char* const k_nomi[N_LINGUE] = { '+', '.join(cs(NOMI[l]) for l in L)+' };\n')
    f.write('static const char* const k_testi[N_LINGUE][N_TESTI] = {\n')
    for i,l in enumerate(L): f.write('  { '+',\n    '.join(cs(v[i]) for v in T.values())+' },\n')
    f.write('};\n')
d=bytearray(open(sys.argv[1],'rb').read()); g=lambda c:bytes(d[c*32:c*32+32])
tl=[a if not b else 0 for a,b in zip(g(0xA4),g(0x6E))]   # tilde di ñ senza la n
for base,slot in((0x61,0xB0),(0x6F,0xB1)):
    q=bytearray(g(base))
    for i in range(32):
        if i<10: q[i]|=g(0xA4)[i]
    d[slot*32:slot*32+32]=q
with open('carattere.h','w') as f: f.write('// Generato da lingue.py\n#pragma once\n_Alignas(16) static const unsigned char k_carattere[]={'+','.join(map(str,d))+'};\n')
print(len(T),'testi x',len(L))
