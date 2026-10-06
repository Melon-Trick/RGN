# Identités complètes déjà retenues par le cache CBS

PLAN-001 / ARCH-001, **6 octobre 2026**, référence `5121a0e5`.
Le cache possède déjà les identités des relaxations complètes. Les consulter
pour sélectionner du travail ne doit ni admettre de mémoire ni consommer un
certificat par une lecture gratuite. Un nouveau contrat privé expose donc
uniquement un booléen de présence actuelle, sans coût ni référence échappée.

`CbsPairRetainedIdentityStorage` exige une opération const/noexcept. Route
et masque sont les seuls kinds de requête. Les deux dispositions existantes
partagent le moteur et les prédicats d’identité ; le test de masque valide
ses invariants avant décodage compact. Un résultat vrai n’est ni une borne,
ni un certificat positif, ni une preuve de faisabilité. Le consommateur devra
encore payer la sonde normale ; une éviction intermédiaire pourra la refuser.
Ce lot fournit le service : la sélection actuelle n’est pas remplacée.

## Quatre catégories retenues

1. **Contrat et ownership** : API manquante rouge sur la référence ; quatre
   refus structurels (absent, mutable, throwing, mauvais résultat), neuf refus
   de requête/discriminateur. 393 216 publications sur les deux dispositions,
   tous les bits de masque, ticks64, acteurs64/32, complétudes indépendantes,
   noPath et zéro signé. Chaque mot d’identité est varié ; les collisions,
   évictions et copies sont vérifiées. 786 434 lectures payées attendues, aucun
   travail de métadonnée ; slots64/56, mot privé conservé, PMR libéré. Les18
   anciens refus quota/annulation/OOM restent exercés.
2. **Portabilité** : Clang22/Linux et GCC13/Windows stricts produisent le
   même relevé. ASan/UBSan ciblés passent. Le premier partage retournant une
   estimation optionnelle produisait des binaires différents ; l’ajustement
   du seul prédicat d’identité est conservé avec ses relevés intermédiaires.
3. **Consommateurs et diagnostic réel** : framework1/CBS11 passent via
   `development.py`. Bibliothèque native et Studio headless identiques octet
   par octet à5121a0e5 ; les anciennes campagnes larges ne sont pas relancées
   ni réannoncées. Le diagnostic privé reproduit tous les champs non temporels
   de quatre originaux : triangles33/0/52/12 pour12 aller/retour puis24
   aller/retour ; aucun quatrième hint ni membre dans les quatre cas. Les
   compteurs privés sont hors PMR, sans verdict de timing/mémoire totale.
4. **Architecture** : getter distinct du port payé, propriétaire stable et
   query-local, validation/encodage/predicats partagés, aucun pool ni callback,
   pas de mode public/ABI/Java modifié. Deux unités réelles passent l’analyse
   stricte ; les mesures de complexité et sources sont archivées. Audit global
   ARCH-001 ouvert.

Deux12 arrivent ; huit24 restent au million de contrôles dans la qualification
de référence. Ce diagnostic ne transforme aucun refus en arrivée. Prochaine
action : composer la présence exacte du cache avec le graphe d’indices derrière
un contrat de stratégie, puis vérifier le candidat contre les gardes originaux.
Les onze tickets restent actifs ; seuils et contre-exemples conservés.

Archive CRC et SHA par entrée vérifiés. Les scènes/rapports, commandes,
sources, référence rouge et recettes sont conservés ; les binaires sont exclus.
Pour le feedback : `tools/test/DEVELOPMENT.md`. Les producteurs dans l’archive
utilisent les arbres et références nommés dans leurs arguments/relevés.
