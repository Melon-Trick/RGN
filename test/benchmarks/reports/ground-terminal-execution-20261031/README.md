# Protocole partagé d’exécution terminale privée

31 octobre 2026 — ARCH-001/KIN-001 ; référence `ad8609f2`.

L’application terminale du test court passe maintenant par un propriétaire commun,
`GroundTerminalExecution`, réutilisable par le trajet long sans copie de boucle.
Le World reste l’unique autorité physique. Aucun algorithme, mode public, ABI,
défaut, horizon ou budget de production ne change ; ce lot reste privé aux tests.

Le propriétaire conserve uniquement séquence, phase et nombre de reçus terminés.
Le port statique `GroundTerminalAttempt` compose replay fermé et application unique.
Profil/support/World restent chez le caller sérialisé : ils doivent demeurer fixes
pendant la séquence, sans mutation/reentry sauf applications acquittées. La première
source reste celle de la préparation ; une recapture équivalente n’est autorisée
que dans ce même appel sérialisé, sans renouvellement de permission/source.

| Contrat | Propriétaire |
| --- | --- |
| Intent/Candidate | Préparateur précédent, paramètres et séquence explicites |
| Certificate | Même certificat du suffixe complet avant chaque application |
| Admission | Attempt : source et permission ; horizon restant vérifié avant replay |
| ExecutionAuthority | World uniquement ; original du reçu retourné |
| Observe | Résultat typé : certificat, application brute, vitesse source et statut ; caller acquitte temps/dérivées/publication |

La phase devient **refused avant** les callbacks/backend. Tout refus ou exception
termine cette séquence ; les appels suivants ne dépensent rien et ne rappellent
pas World. Une séquence terminée n’applique pas de pas supplémentaire. Copie/move
du propriétaire interdits. Le caller garde une seule séquence active par corps.

Un reçu terminé consomme un frame connu même s’il rapporte un échec. Après une
exception post-Update, aucun reçu n’est inventé et aucun rollback physique n’est
annoncé ; le caller doit respecter son contrat de resynchronisation. Un reçu qui
ne correspond pas à la première prévision produit `responseMismatch` et reste
accessible. Les causes de replay, d’application et du certificat initial refusé
sont conservées séparément. Aucun retry/grant implicite.

Pour H commandes : O(H²) replays, O(D) valeurs propres avec D=7 actuateurs et un
certificat constant éventuel de refus initial ; aucune allocation propre ni World/
worker retenu. Backend, callbacks, allocation/destruction conservent leurs coûts.
Le protocole conservateur n’est pas annoncé comme une optimisation.

## Validation ciblée

Seul `lab-physics-branch` construit/rejoué par OS sur les deux arbres existants.
96 variantes par OS : trois échelles, deux axes, deux sens, huit cas regroupés
par leurs contrats. Les60 cas précédents ont des blocs natifs identiques ; les
864 applications normales conservent exactement observations et travail.
La [figure précédente](../ground-terminal-candidate-20261031/actual.png) garde donc
ses données : aucune nouvelle courbe n’a été fabriquée ou régénérée.

- 12 arrivées normales,864 vrais pas par OS ; prévision/acquittement exacts et aucun
  pas après complétion.
- Permission et source :12 refus chacune ; seconde invocation sans travail ni effet.
- Ressources :72 horizons trop courts avant replay/application ;12 refus de quota
  dans le préparateur conservés,12 nouveaux refus dans le replay d’exécution.
  Ces derniers utilisent un ledger indépendant de test, jamais un fallback runtime.
- 12 candidats déjà refusés : handoff sans replay, cause et compte de replay conservés.
- Acquittement après effet :12 reçus en erreur,12 exceptions,12 reçus corrompus.
  Chaque double transfère d’abord **un vrai Update World**, puis injecte uniquement
  l’erreur d’acquittement. Corps réellement avancé, tentative consommée, propriétaire
  refusé ; aucun second Update. Les36 effets réels ne sont pas des arrivées.

Six revues strictes/cognitives passent au seuil25, deux headers formatés LLVM22.
Le premier GCC Windows signalait un accès nullable dans le nouveau test de faute :
remplacé par l’accès typé au variant/optional, sans suppression. L’include direct du
contrat de branche est réparé. Diagnostics initiaux et sources conservés dans les
preuves ; builds existants réutilisés après ces échecs. Aucun autre Native/Java/
Studio/Recast/benchmark/Python général exécuté. Le CLI de trajet n’est pas changé.

## Suite et limites

Raccorder maintenant ce même propriétaire au trajet complet, avant son plafond,
avec horizon restant et ledger d’origine. Le long trajet, les mutations entre
observations, la réentrée hôte, les autres corps et les ports publics ne sont pas
qualifiés par ce passage synchrone. Aucun nouvel Engine, bus global ou modèle de
contact SDK ; ARCH-001/KIN-001 restent ouverts, compteur128/222 inchangé.

Le manifeste conserve commandes, sources et preuves positives/négatives. Aucun
SDK/worktree dupliqué ; stockage du lot borné et retrait vérifié dans `storage.json`.

Stockage clos : 102 fichiers, 2642728 octets Windows
vérifiés puis retirés ; archive 63740 octets. Scratch Linux final
absent ; aucune prétention de rétention complète de l’ancien `/tmp`.
