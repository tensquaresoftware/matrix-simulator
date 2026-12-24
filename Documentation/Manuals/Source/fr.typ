// Typst French body — canonical user-manual source.
#import "theme.typ": callout, shot

= 1. Bienvenue dans le Matrix-Simulator
<1-bienvenue-dans-le-matrix-simulator>

Le #strong[Matrix-Simulator] est une petite application autonome qui se comporte, en MIDI, comme un Oberheim #strong[Matrix-1000], #strong[Matrix-6] ou #strong[Matrix-6R]. Elle a été écrite pour qu’un éditeur MIDI — d’abord le #strong[Matrix-Control] — puisse détecter une machine Matrix lorsque le vrai synthétiseur n’est pas sur le bureau : à la maison, en déplacement, ou pendant le développement.

Le Matrix-Simulator ne produit #strong[pas] de son et n’édite #strong[pas] de patches. Il répond aux questions d’identification envoyées par un éditeur, puis attend. Le reste (notes, dumps de patches, édition Master) reste l’affaire du vrai synthé, ou n’a tout simplement pas lieu.

#shot("01-main-window.png", [Fenêtre principale du Matrix-Simulator.], width: 72%)

== À qui s’adresse ce manuel
<a-qui-sadresse-ce-manuel>

Ce manuel s’adresse à toute personne qui souhaite faire tourner le Matrix-Simulator à côté d’un éditeur MIDI : l’auteur du Matrix-Control, un autre développeur d’éditeur Matrix, ou un possesseur de Matrix qui veut essayer un éditeur sans le matériel à portée de main.

Vous n’avez rien à compiler. Téléchargez le ZIP de votre système, ouvrez l’application, et reliez-la à votre éditeur par des ports MIDI virtuels.

== Crédits et contact
<crédits-et-contact>

Le Matrix-Simulator est publié par #strong[Ten Square Software]. Le numéro de version apparaît dans la fenêtre principale, à côté de `(App v…)`.

= 2. Ce dont vous avez besoin
<2-ce-dont-vous-avez-besoin>

- Un ordinateur sous #strong[macOS], #strong[Windows] ou #strong[Linux]
- L’application Matrix-Simulator pour ce système
- Un #strong[éditeur MIDI] qui recherche un Matrix-1000 ou un Matrix-6/6R (par exemple le Matrix-Control)
- Une liaison #strong[MIDI virtuelle] entre les deux applications, afin qu’elles dialoguent sur le même ordinateur sans câble

Vous n’avez #strong[pas] besoin d’un synthétiseur Matrix, d’une interface MIDI, ni de câbles audio. Cela appartient aux séances avec le vrai matériel.

Une interface MIDI physique reste utilisable si vous préférez faire passer l’éditeur et le simulateur par des ports matériels. Les ports virtuels restent plus simples sur un seul ordinateur.

= 3. Installer le Matrix-Simulator
<3-installer-le-matrix-simulator>

Le Matrix-Simulator est fourni dans une #strong[archive ZIP], sans assistant d’installation. Extrayez l’archive, puis lancez l’application. Il n’y a pas de plugin à copier dans un dossier de DAW.

Le ZIP contient l’application de votre système, le fichier `LICENSE`, un court `README.txt`, et un dossier `Documentation/` avec ce manuel utilisateur en français et en anglais.

Les binaires officiels sont libres d’usage, y compris pour une production musicale commerciale. Les limites de redistribution sont décrites dans `LICENSE`.

== Installation sous macOS
<installation-sous-macos>

Extrayez le ZIP avec le Finder, l’Utilitaire d’archive, ou `ditto -x -k`. Évitez l’outil en ligne de commande `unzip` : il peut casser la signature de l’application.

L’archive macOS est une version #strong[Universal] : la même application fonctionne sur Mac Apple Silicon et sur Mac Intel.

L’application n’est pas notariée. Au premier lancement, macOS peut la bloquer. Ouvrez l’application une première fois, puis allez dans #strong[Réglages Système] → #strong[Confidentialité et sécurité] et cliquez sur #strong[Ouvrir quand même].

== Installation sous Windows
<installation-sous-windows>

Entrez dans le dossier extrait et lancez `Matrix-Simulator.exe`.

Si SmartScreen affiche « Windows a protégé votre ordinateur », cliquez sur #strong[Informations complémentaires], puis sur #strong[Exécuter quand même].

== Installation sous Linux
<installation-sous-linux>

Entrez dans le dossier extrait. Si le système refuse de lancer l’application, rendez le fichier exécutable une fois :

#raw(block: true, lang: "bash", "chmod +x Matrix-Simulator\n./Matrix-Simulator")

= 4. Préparer une liaison MIDI
<4-préparer-une-liaison-midi>

L’éditeur et le Matrix-Simulator doivent se voir à travers des ports MIDI. Sur un même ordinateur, créez un chemin MIDI virtuel #strong[avant] d’attendre que l’éditeur détecte un synthé.

Utilisez #strong[deux ports distincts] dès que possible : un pour les messages qui #strong[vont] vers le simulateur, et un pour les réponses qui #strong[reviennent] vers l’éditeur.

== macOS
<macos>

Ouvrez #strong[Configuration audio et MIDI] → #strong[Studio MIDI], double-cliquez sur #strong[Gestionnaire IAC], cochez #strong[Le périphérique est en ligne], et ajoutez deux bus si besoin (par exemple `Bus 1` et `Bus 2`). D’autres outils MIDI virtuels conviennent également, dès lors que les deux applications peuvent ouvrir les ports.

== Windows
<windows>

Windows n’inclut pas de câble MIDI virtuel par défaut. Installez un pilote MIDI virtuel tel que loopMIDI, puis créez deux ports.

== Linux
<linux>

Utilisez les moyens MIDI virtuels de votre installation (ALSA, JACK ou PipeWire). Créez deux ports que les deux applications peuvent ouvrir.

= 5. Lancer le Matrix-Simulator
<5-lancer-le-matrix-simulator>

Lancez le Matrix-Simulator. La fenêtre mémorise le dernier profil, les chiffres de firmware et les ports MIDI.

Ensuite :

+ Choisissez un `Synth Profile` (#link(<7-choisir-un-profil-de-synthé>)[section 7]).
+ Laissez `Firmware (4 digits)` à `111`, sauf si vous voulez un autre numéro de version.
+ Sélectionnez `MIDI From`, puis `MIDI To`.
+ Ouvrez l’éditeur MIDI et pointez ses ports vers le simulateur (#link(<8-relier-un-éditeur-midi>)[section 8]).

Le journal `Status` confirme que le simulateur écoute et qu’il est prêt à répondre.

= 6. Fenêtre principale
<6-fenêtre-principale>

La fenêtre est volontairement petite. De haut en bas :

#figure(
  table(
    columns: (auto, 1fr),
    table.header([Commande], [Rôle]),
    [`Options`], [Ouvre `Active MIDI Ports…`, où vous choisissez quels ports apparaissent dans les listes.],
    [`Synth Profile`], [Choisit l’identité Matrix présentée par le simulateur.],
    [`Firmware (4 digits)`], [Chiffres de version envoyés avec une réponse d’identification. Chiffres seulement, sans point décimal. `111` signifie la version 1.11.],
    [`MIDI From`], [Port sur lequel le simulateur #strong[écoute] l’éditeur.],
    [`MIDI To`], [Port sur lequel le simulateur #strong[répond] à l’éditeur.],
    [`Refresh Ports`], [Recharge tout de suite les listes de ports MIDI. Le simulateur les actualise également tout seul toutes les quelques secondes.],
    [`Clear Logs`], [Vide la zone `Status`.],
    [`(App v…)`], [Version du Matrix-Simulator.],
    [`Status`], [Journal daté des ports, des demandes d’identification et des réponses.],
  ),
  kind: table,
)

Les noms `MIDI From` et `MIDI To` sont pris du point de vue du #strong[simulateur] : les messages #strong[arrivent] de l’éditeur, les réponses #strong[partent] vers l’éditeur.

= 7. Choisir un profil de synthé
<7-choisir-un-profil-de-synthé>

Choisissez le profil qui correspond à la machine que l’éditeur doit croire connectée.

#figure(
  table(
    columns: (auto, 1fr),
    table.header([Profil], [Comportement]),
    [`Matrix-1000`], [Répond à une demande d’identification comme un Matrix-1000.],
    [`Matrix-6/6R (realistic)`], [Reste silencieux face à une demande d’identification, comme beaucoup de vrais Matrix-6/6R. Lorsque l’éditeur demande ensuite les paramètres Master, le simulateur envoie une courte réponse de découverte afin que l’éditeur puisse déverrouiller la famille Matrix-6.],
    [`Matrix-6/6R (provisional inquiry)`], [Répond à une demande d’identification comme un Matrix-6/6R. Utile lorsque vous voulez le chemin d’identification le plus simple.],
    [`Unknown Device`], [Répond comme une machine de la famille Oberheim qui n’est ni un Matrix-1000 ni un Matrix-6/6R. Utile pour vérifier comment un éditeur traite une identité inattendue.],
  ),
  kind: table,
)

Pour le travail courant avec le Matrix-Control, commencez par `Matrix-1000`. Utilisez `Matrix-6/6R (realistic)` lorsque vous voulez exercer le chemin de repli que le Matrix-Control emprunte après une identification silencieuse.

Le champ firmware accepte jusqu’à quatre chiffres. Si vous le laissez vide, le simulateur rétablit `111`.

= 8. Relier un éditeur MIDI
<8-relier-un-éditeur-midi>

Croisez les ports. La #strong[sortie] MIDI de l’éditeur va vers le `MIDI From` du simulateur. L’#strong[entrée] MIDI de l’éditeur vient du `MIDI To` du simulateur.

#raw(block: true, lang: none, "Sortie MIDI de l’éditeur  -->  Simulateur \"MIDI From\"\nEntrée MIDI de l’éditeur  <--  Simulateur \"MIDI To\"")

Avec le #strong[Matrix-Control], dont les libellés `SYNTH FROM` / `SYNTH TO` restent centrés sur le synthé, cela revient à croiser les choix de ports entre les deux applications :

- Matrix-Control `SYNTH TO` → le même port virtuel que le `MIDI From` du simulateur
- Matrix-Control `SYNTH FROM` → le même port virtuel que le `MIDI To` du simulateur

Demandez ensuite à l’éditeur de détecter le synthé, ou laissez-le simplement envoyer sa demande d’identification habituelle.

- Avec `Matrix-1000`, `Matrix-6/6R (provisional inquiry)` ou `Unknown Device`, l’éditeur doit recevoir une réponse d’identification conforme au profil.
- Avec `Matrix-6/6R (realistic)`, l’identification reste silencieuse. Après l’attente du Matrix-Control, celui-ci demande les paramètres Master ; le simulateur répond, et le Matrix-Control peut déverrouiller la famille Matrix-6.

Laissez le Matrix-Simulator ouvert pendant que vous utilisez l’éditeur. Le fermer retire la machine virtuelle.

= 9. Journal Status et ports MIDI
<9-journal-status-et-ports-midi>

Le journal `Status` est l’endroit à consulter lorsqu’une liaison ne s’établit pas. On y lit notamment l’écoute sur `MIDI From`, la réponse sur `MIDI To`, une réponse d’identification, ou une réponse Master de découverte.

Si `MIDI From` et `MIDI To` affichent le #strong[même nom], le journal vous prévient. Préférez deux ports virtuels distincts : un nom partagé signifie souvent que les deux sens sont tombés sur le même bus.

Après une déconnexion puis une reconnexion MIDI virtuelle, le simulateur tente de rétablir les derniers ports mémorisés.

== Active MIDI Ports
<active-midi-ports>

Choisissez `Options` → `Active MIDI Ports…`. Deux listes apparaissent : `Active MIDI inputs` et `Active MIDI outputs`. Décochez les ports que vous ne voulez pas voir dans `MIDI From` et `MIDI To`. Cela garde lisibles les longues listes du système.

= 10. Ce que le simulateur ne fait pas
<10-ce-que-le-simulateur-ne-fait-pas>

Le Matrix-Simulator est un remplaçant d’identification. Il ne joue pas de notes et ne génère pas d’audio. Il ne stocke, ne charge ni n’édite de patches. Il n’édite pas les paramètres Master au-delà de la courte réponse de découverte du profil Matrix-6/6R réaliste. Il ne remplace pas un vrai Matrix-1000, Matrix-6 ou Matrix-6R pour le sound design.

Si l’éditeur a besoin d’un vrai dialogue de synthé après la détection, branchez la machine réelle.

= 11. Dépannage
<11-dépannage>

#figure(
  table(
    columns: (0.85fr, 1.15fr),
    table.header(repeat: true, [Symptôme], [Que faire]),
    [L’éditeur ne trouve jamais de synthé], [Vérifiez que les deux applications sont ouvertes, que `MIDI From` et `MIDI To` ne sont pas sur `(none)`, et que les ports de l’éditeur sont croisés comme à la #link(<8-relier-un-éditeur-midi>)[section 8]. Créez ou activez d’abord les ports MIDI virtuels (#link(<4-préparer-une-liaison-midi>)[section 4]).],
    [`MIDI From` ou `MIDI To` reste vide], [Cliquez sur `Refresh Ports`. Ouvrez `Options` → `Active MIDI Ports…` et vérifiez que les ports utiles sont cochés.],
    [Le journal indique que MIDI To n’est pas ouvert], [Sélectionnez un port `MIDI To`. Le simulateur ne peut pas répondre sans lui.],
    [Le journal prévient d’un même nom affiché], [Choisissez deux ports virtuels distincts pour `MIDI From` et `MIDI To`.],
    [Matrix-6/6R realistic : l’éditeur attend, puis se connecte], [Cette attente est normale. Le profil réaliste ignore l’identification et répond à la demande Master suivante.],
    [macOS bloque l’application], [Extrayez avec le Finder ou l’Utilitaire d’archive, puis utilisez #strong[Ouvrir quand même] dans #strong[Confidentialité et sécurité] (#link(<installation-sous-macos>)[section 3]).],
    [Avertissement SmartScreen sous Windows], [Cliquez sur #strong[Informations complémentaires], puis sur #strong[Exécuter quand même] (#link(<installation-sous-windows>)[section 3]).],
  ),
  kind: table,
)

= 12. Lexique
<lexique>

#figure(
  table(
    columns: (auto, 1fr),
    table.header([Terme], [Définition]),
    [#strong[Active MIDI Ports]], [Fenêtre `Options` qui filtre les ports MIDI proposés dans `MIDI From` et `MIDI To`.],
    [#strong[Application autonome]], [Programme lancé tout seul, et non comme plugin dans un DAW.],
    [#strong[Device Inquiry]], [Demande d’identification MIDI standard. Un éditeur demande « qui est là ? » ; une machine qui la prend en charge répond par son identité.],
    [#strong[Éditeur MIDI]], [Logiciel qui dialogue avec un synthé en MIDI, comme le Matrix-Control.],
    [#strong[Firmware]], [Numéro de version d’un synthé. Dans le simulateur, saisi en quatre chiffres au plus (`111` pour 1.11).],
    [#strong[Gestionnaire IAC]], [Pilote MIDI virtuel intégré à macOS. On l’active dans Configuration audio et MIDI.],
    [#strong[Master]], [Réglages globaux d’un synthé Matrix, distincts d’un patch. Le profil Matrix-6/6R réaliste répond à une demande Master par une courte réponse de découverte.],
    [#strong[Matrix-1000]], [Synthétiseur rack Oberheim. Profil par défaut du Matrix-Simulator.],
    [#strong[Matrix-6 / Matrix-6R]], [Membres clavier et rack de la même famille Oberheim. Deux profils du simulateur les couvrent.],
    [#strong[MIDI]], [Protocole qui permet aux instruments, ordinateurs et logiciels d’échanger notes et commandes.],
    [`MIDI From` / `MIDI To`], [Ports du simulateur : écouter l’éditeur / répondre à l’éditeur.],
    [#strong[Port MIDI virtuel]], [Câble MIDI logiciel à l’intérieur de l’ordinateur, utilisé lorsque deux applications doivent dialoguer sans interface matérielle.],
    [`SYNTH FROM` / `SYNTH TO`], [Libellés du Matrix-Control pour les ports depuis / vers le synthé. Croisez-les avec les ports du simulateur (#link(<8-relier-un-éditeur-midi>)[section 8]).],
    [#strong[SysEx]], [Messages MIDI détaillés propres à une marque ou un modèle (#emph[System Exclusive]). L’identification et les messages Master empruntent ce chemin.],
  ),
  kind: table,
)

= 13. Signaler une erreur
<signaler-une-erreur>

Vous avez repéré une incohérence entre ce que vous voyez à l’écran et ce manuel utilisateur ? Écrivez à #link("mailto:tensquaresoftware@gmail.com?subject=Matrix-Simulator%20%E2%80%94%20%C3%80%20propos%20du%20manuel%20utilisateur")[tensquaresoftware\@gmail.com].

Indiquez si possible la version du logiciel (`(App v…)` dans la fenêtre principale), votre système, le `Synth Profile` utilisé, et une capture du journal `Status` si elle clarifie le problème.

Merci pour votre contribution ! :-)
