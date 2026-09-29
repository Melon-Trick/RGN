# Pas physique différé — 29 septembre 2026

Base `46a5fa90`, Windows ARM64 Release, Ground/avoidance activés et profil minimal.
ABI 1.120 : 551 fonctions, 51 configurations, table 4 440 octets. Les anciens
offsets restent en place ; exports et layout historique 1.7 sont contrôlés.

Le contrat optionnel `IPhysicalAvoidanceStep` réutilise `IntentStep`, le noyau de
prévision et le certificat de publication existants. Le chemin rapide ne crée
pas de travail. Le chemin froid capture sans publier, s'exécute séparément puis
termine une fois sur son propriétaire. Il garde le candidat réactif original
pour les refus optionnels ; annulation, péremption et exception ne le publient pas.
Les mutations du solveur invalident son ticket courant, sans compteur global.

Validation conservée dans `validation.tar.xz`, avec empreintes dans `manifest.json` :

- 10 contrats natifs/Studio et toute la suite Java FFM, Spotless et Javadoc passent
  en 53,24 s ; final ciblé 3/3 après ajout des exceptions/annulations, 2,69 s.
- Profil minimal 7/7 et Java, 18,79 s. Son premier refus d'exports détectait les
  deux nouvelles fonctions absentes du manifeste ; manifeste complété puis rejoué.
- Premier passage Java : formatage ; second : mauvais nom de setter dans le
  nouveau test. Corrigés puis suite entière réussie, traces initiales conservées.
- 13 unités clang-tidy passent. JSCPD : zéro clone aux seuils du dépôt dans les
  sept unités natives d'intentions (1 071 lignes), pas une garantie globale.
- Équivalence synchrone/différée avec prévision réussie et repli réactif refusé ;
  worker bloqué dans un véritable oracle et 60 polls sans publication ; parcours
  complet identique jusqu'au repos ; péremption, mauvaise instance, double fin,
  annulations avant/pendant certificat et exceptions de certificat vérifiées.
- C et Java exercent le chemin immédiat, un groupe physiquement incompatible,
  puis les mutations pendant un travail requis. La configuration Java est chaînée.
- Huit replays historiques de patrouille/vol, mondes originaux/modifiés, deux sens :
  payloads physiques et rapports identiques à la base ; `equivalence.json` exclut
  seulement `agents[*].query_ms` des payloads sélectionnés. Temps globaux de build
  et rendu hors de cette sélection. Sources de référence conservées dans le lot
  précédent `intent-phases-20260929`.

Comparatifs `avoidance`, huit alternances et contrôles de référence, politiques
du framework inchangées : référence immédiate 60,017 ms / candidat 60,190 ms ;
référence historique `209a4af3` 57,846 ms / candidat 59,993 ms, plafond 63,631 ms.
Checksums et métriques fonctionnelles passent. Il s'agit des médianes de durée
de processus du framework. Les verdicts sont ceux de `benchmarks.avoidance`,
le champ global `passed` du rapport partiel n'étant pas une campagne complète.

Studio utilise encore le pas synchrone en cours de simulation : sa suspension,
ses événements terminaux, sa timeline et la latence UI restent à raccorder.
Ce lot ne clôt ni PLAN-001 ni l'audit architectural global. Aucun nouveau résultat
Linux, macOS ou GPU n'est annoncé.
