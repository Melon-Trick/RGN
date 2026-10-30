# Ground : séparer progression et réponse d’exécution

30 octobre 2026 — KIN-001 / ARCH-001. Diagnostic **Windows seulement**, sans
modification de production, de configuration ou des plafonds. Les refus
historiques restent des échecs. Ce lot remplace l’hypothèse d’une seule cause
par trois observations reproductibles ; il ne livre pas leur correctif.

![Comparaison des deux hôtes](outcomes.png)

Chaque ligne couvre12 configurations : trois échelles, deux orientations XY,
deux sens initiaux, puis retour avec le même propriétaire. `Round trips` compte
les allers-retours entièrement terminés ; `Source losses` les observations
sorties du support retenu ; `Step caps` les autres parcours incomplets. Le
plafond reste2 048 pas par trajet, avec32 pas de maintien après une arrivée.
La table provient des sorties natives conservées et a été inspectée.

## Trois expériences distinctes

1. **Exécution physique inchangée,36 configurations.** Une copie de la seule
   fixture ajoute des lectures du certificat autour de `PhysicsWorld::step`.
   Les bibliothèques et corps Jolt existants restent inchangés. En linéaire,
   les12 CSV sont identiques octet par octet au témoin parent :7 refus et5
   plafonds, un trajet simple terminé, aucun aller-retour complet. Dans les7
   refus, le dernier déplacement commandé était permis, mais le déplacement
   réellement observé sort du support ; le contrôleur refuse au tick suivant.
   Les deux préparateurs natifs7/8 terminent chacun12/12 allers-retours sans
   perte de support, malgré des différences commande/réponse physique. Une
   différence seule ne prouve donc pas un échec. Aucun choix automatique de
   ces modes, fallback ou modification du mode0 n’est intégré.
2. **Contrôle cinématique séparé,36 configurations.** La même route initiale
   est exécutée par `position += velocity * dt`, avec vitesse et accélération
   effectivement intégrées ; aucun déplacement du corps Jolt n’est prétendu.
   L’oracle d’arrivée est l’endpoint projeté du provider, conformément au
   contrat natif, et la distance au but demandé est aussi enregistrée. En
   linéaire,10/12 allers-retours terminent,21 trajets simples arrivent, deux
   atteignent le plafond sans refus de support. Les modes7/8 terminent chacun
   les24 trajets simples. Les7 pertes physiques de support ont disparu.
   Le contrôle ne valide ni sommeil, contacts, ni retour à la hauteur physique.
3. **Enveloppe baked complète,12 configurations physiques.** Un provider
   explicite est enregistré dans Engine après la même construction ; ses
   triangles de détail complets sont capturés via `debugSurface`. Le certificat
   Ground existant vérifie cette surface indépendamment du corridor choisi,
   avec la même déviation verticale et le nombre réel de triangles comme cap
   de cette inspection. Les12 CSV restent identiques à l’expérience1. Les7
   premiers états perdus sont aussi refusés par la surface baked complète,
   comme leurs cordes réelles. Ajouter seulement des polygones au corridor
   retenu ne suffit donc pas à admettre ces sept états sous ce certificat.
   Ce diagnostic ne projette aucune pose et ne remplace aucun certificat live.

Exemple du premier refus, échelle0,5 : avant le pas358,
`(-0.306221604,0.68875581,-0.000254780054)` ; déplacement commandé vers
`(-0.299099088,0.690180302,0.000518013258)` permis. La pose réellement reçue
est `(-0.299095422,0.690176666,-0.000312179327)`, hors enveloppe. La commande
certifiée n’est donc pas un certificat de ce déplacement physique différent.
Le témoin géométrique au sol du lot parent reste conservé ; ce n’est pas une
preuve de tous les contacts ni une borne des impulsions futures.

Les cinq plafonds physiques restent presque immobiles près d’un waypoint :
déplacement sur les64 dernières observations inférieur à0,001 unité dans
chaque cas ; XY à moins de0,00001 du waypoint, Z inférieur à sa hauteur
rasterisée. Ces nombres sont **des mesures de diagnostic**, pas des tolérances
de production. Exemple : Z0,00681141019 pour cible0,0249999762 et demande
verticale0,0764679909. Ils ne sont pas assimilés aux deux plafonds cinématiques,
qui avancent encore de plus de0,45 unité sur leurs64 dernières observations.
Leur seule présence ne justifie pas une hausse du budget ni une cause unique.

## Propriétaires et décision d’architecture

| Rôle | Propriétaire actuel et limite établie |
| --- | --- |
| Intent | Engine et contrôleur suivent le but résolu et leurs réglages publics. |
| Candidate | Le contrôleur ordinaire propose une vitesse ; le servo Lab prépare une force plafonnée. Ces propositions ont des sémantiques différentes. |
| Certificate | Le contrôleur vérifie son déplacement exact sous support baked retenu. Le certificat n’inclut pas la réponse du corps Jolt. Une lecture géométrique actuelle n’est pas un forecast. |
| Admission | Les publications natives n’annulent pas un pas physique déjà effectué. Un refus suivant n’est pas un rollback ni une permission de retry. |
| ExecutionAuthority | World reste le seul écrivain du corps ; les poses, vitesses, gravité et contacts observés ne sont pas remplacés par le résultat voulu. |

Le port existant `INavigationMotionModel` et `driveMovement` savent préparer
un état complet puis certifier sa corde avant publication. Ils restent les
premiers propriétaires à examiner pour une adaptation compatible. Leur entrée
est un contrôle normalisé ; ce n’est pas déjà un modèle de notre servo à
vitesse demandée, ni du solveur de contact Jolt. Une simple requête de
chevauchement ne fournit pas ses impulsions, son état de solveur ou son futur
support. Aucun nouveau port public n’est justifié par son seul nom manquant.

**Prochaine tranche :** établir puis qualifier la correspondance entre candidat
de trajectoire, actionnement et réponse admise, avant d’intégrer une nouvelle
réparation au contrôleur. Partager l’actuation pure existante et réutiliser les
propriétaires modèle/certification quand leurs contrats correspondent ; garder
les capacités impossibles explicitement refusées. Séparer le cas de progression
linéaire encore mobile des cinq attracteurs physiques. Ne pas corriger les7
refus par extension du corridor, position projetée substituée à l’observation,
gravité supprimée, marge réduite ou changement silencieux de mode.

SRP : instrumentation et contre-factuel restent dans des probes de fixture,
aucun algorithme d’hôte injecté au noyau. LSP : aucun hôte exact n’est présenté
comme interchangeable avec Jolt ; leurs observations et limites restent
distinctes. ISP/DIP/OCP : les propriétaires et ports existants restent inchangés,
sans nouveau bus, interface artificielle ou chemin concurrent de production.
Il ne s’agit pas d’une optimisation ; aucune amélioration CPU n’est revendiquée.

## Documentation primaire consultée

La [documentation Jolt5.5](https://jrouwe.github.io/JoltPhysicsDocs/5.5.0/index.html)
distingue les corps déplacés par forces et par vitesses ainsi que les deux
contrôleurs de personnage. Elle ne promet pas que notre servo restitue une
commande native exacte aux contacts. La
[documentation Detour](https://recastnav.com/classdtPathCorridor.html) décrit
l’ajustement de corridor après les imprécisions de locomotion. Notre diagnostic
sur la surface complète écarte l’idée que cet ajustement, à lui seul, certifierait
les sept poses sous l’enveloppe baked actuelle. Ces sources éclairent les
contrats ; elles ne constituent pas la preuve d’une adaptation déjà livrée.

## Validation et rétention

Les trois probes sont compilés avec la commande/outillage du cache Windows
et leurs bibliothèques existantes ; une seule fixture source copiée par variante,
aucun SDK, nouveau build ou World live cloné. Trois compilations avec les
warnings du dépôt passent. Les84 configurations diagnostiques sont conservées
avec leurs codes de sortie attendus, y compris les échecs. Les trois modes
physiques et cinématiques ont les mêmes12 routes initiales par mode.

`development.py --scope lab-ground-physics --build build/Windows/editor
--configuration Release --jobs 2 --timeout 120` passe son unique CTest. Ses12
CSV plats restent identiques au parent. Aucun passage Linux, Java, Studio,
benchmark ou global n’est déduit. Aucun code de production ou test permanent
n’est modifié ; aucun test global n’est relancé.

`verify.py` relit les sorties natives, les archives présentes et parentes,
les12 échecs inchangés, les12 captures plates, les commandes/reçus et les
empreintes des sources ; `--check-source` vérifie aussi le checkout courant.
Les sorties diagnostiques et sources restent dans `evidence.tar.xz`, les
objets/exécutables reconstructibles sont identifiés par empreinte puis retirés
après vérification. `storage.json` décrit ce retrait borné. Les références et
builds configurés restent conservés. Remaining128/222,94 ouvertes, aucun ticket
ouvert transformé en passage et aucune qualification physique générale.

```powershell
python -B -X utf8 test/benchmarks/reports/ground-execution-gap-20261030/verify.py --check-source
```
