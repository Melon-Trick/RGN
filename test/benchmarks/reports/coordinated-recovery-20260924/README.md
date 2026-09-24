# Recalage coordonné — 24 septembre 2026

Base `f0f366bb`, Windows ARM64 Release, LLVM/MinGW 20260826, Java 25.0.3.
Les hashes des sources et binaires sont dans [provenance.json](provenance.json).

Le groupe est prévu depuis les observations réelles, puis publié atomiquement.
Le refus conserve les anciens horaires, y compris les owners hors du groupe.
Engine reprend ses contrôleurs conservés ; Studio utilise la même primitive,
avec réglages persistés, déclenchement au prochain pas et révisions de timeline.
L'ABI 1.81 et les chaînes C++/Java exposent les mêmes limites.

- Suite native : **171/171** ; `undulating-links` passe en 327,13 s.
- Complément natif : deux agents déviés avec élan, quotas, conflits externes,
  doublons, arrivée au repos ; **64 agents** à vitesses différentes reprennent
  ensemble et arrivent. Une mesure du recalage vaut **173,005 ms / 9 864 points** :
  c'est un coût à optimiser, pas une garantie de temps réel.
- Minimal : **131/131**. Le premier essai conserve son timeout à 60 s du garde
  de parité Java. Ses lectures et scans répétés sont mutualisés sans changer les
  contrôles ni le délai : les tests de mutations passent en **3,564 s**, puis la
  suite minimale complète passe en 29,32 s.
- Studio : croisement dans les deux sens, reprise de deux agents mobiles,
  conservation de l'historique, persistance et refus. Le nouveau corpus Recast
  couvre huit paires × terrain initial/édité × deux sens : **26/32 arrivées**,
  six refus de chemin préexistants ; **22 recalages** en déplacement réussissent.
  Quatre parcours finissent avant le pas de déclenchement. [Résultats](corpus.json).
- Java : suite FFM réelle, dispositions mémoire, Gradle build et publication
  passent ; **454 entrées C / 42 configurations**, mutations du garde comprises.
- Clang-tidy : **17/17 unités** modifiées acceptées. L'audit AST analyse 1 392
  fichiers / 8 053 méthodes, avec 157 fichiers comportant une erreur de parse :
  aucune méthode substantielle exacte du code de production dans ce périmètre.
  jscpd strict reste refusé sur quatre blocs d'import Java déjà présents ; ni
  ses seuils ni ses fichiers d'entrée ne sont assouplis.
- Les trois comparaisons contrôlées Engine, suivi et trajectoire passent dans
  le framework existant contre `441c3faa`, métriques et seuils inchangés.
  [Mesures](timings.json) : `diagnostic_passed=true` ; ce diagnostic ciblé n'est
  pas une nouvelle campagne globale du framework.

[Logs, XML, scripts et rapports natifs complets](validation.tar.xz) conservent
également les erreurs de compilation/lint corrigées et le timeout initial.
La suite native complète précède le complément de charge à 64 agents ; ce
contrat et les consommateurs modifiés sont ensuite rejoués séparément et dans
le profil minimal, sans répéter les autres tests inchangés.

![Recalage pendant le mouvement, sans arrêt artificiel](recovery.png)

L'image provient du runner natif et affiche l'instant mesuré du recalage.
Les vitesses des deux agents se superposent dans ce cas à deux voies.

Restent ouverts : freinage coordonné quand une reprise est refusée, replans après
mutation, actions et modèles dynamiques, arbitrage anti-oscillation, intégrations
incrémentales/flow fields et formations/CBS, GPU après profilage. L'admission de
trajectoires cinématiques ne certifie pas ces capacités ; PLAN-001 reste partiel.
