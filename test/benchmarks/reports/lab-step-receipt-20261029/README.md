# Reçu du pas physique et consommation par LabRunner

KIN-001/ARCH-001, 29 octobre 2026, base `86103bf2`.
Un échec après `Jolt::Update` avait déjà avancé le monde, mais LabRunner
déclarait toute physique non finie et omettait l'intervalle, la dernière frame
et l'heure de l'événement terminal. Le refus avant Update était lui aussi
déclaré non fini. La régression composée reproduit 14 erreurs de finitude,
13 d'horloge, 13 de frame et 13 d'événement avant correction. Le même test final,
relié au seul objet original du Runner, retrouve ces quatre compteurs.

`PhysicsWorld::stepWithReceipt` possède le résultat typé du pas : phase rejetée
ou terminée, cause, observation par valeur, intervalle consommé et masque backend
exact. Un rejet préalable consomme zéro ; tout retour d'Update consomme son
intervalle même sur erreur, indépendamment du déplacement visible. Le booléen
historique `step` reste un adaptateur qui exécute une seule fois le même chemin.
Le reçu factuel ne constitue pas un certificat de collision.

LabRunner consomme le reçu avant la branche d'échec. Finitude, compteurs et
horloge viennent de cette observation ; les échecs terminés finis produisent
une frame terminale même hors cadence. Cette publication lit la vue de navigation
retenue sans republier d'obstacle, admettre de route, replanifier ou retenter
après le refus. Les métriques initiales reflètent désormais la frame initiale,
y compris lorsqu'aucun pas n'est exécuté. Le temps nominal conserve exactement
son calcul historique à intervalle fixe. Aucun nouveau défaut, budget ou seuil.

Cinq catégories ciblées, Windows et Linux :

1. Quatre masques backend × trois ordinaux/intervalles, soit 12 échecs après
   un vrai Update réussi ; un intervalle terminé sans déplacement visible et
   un refus de force avant Update complètent les 14 parcours. Tous gardent
   `passed=false`, la cause physique, la finitude réelle et l'absence de retry.
   Temps, dernière frame et événement concordent ; quatre compteurs à zéro.
2. 288 variantes du producteur (huit masques, trois échelles, sphère/capsule,
   deux axes, trois intervalles) : 252 erreurs tardives, zéro observation périmée,
   576 refus préalables conservés. Phase, masque exact, durée et indépendance
   du snapshot sont vérifiés, avec reprise uniquement sur nouvel appel explicite.
3. Six requêtes directes : NaN, dt nul/négatif, réponse d'amortissement non
   inversible, vitesse et force non représentables. Causes typées, zéro update,
   zéro durée et état conservé.
4. Cinq seuls contrats Lab par OS, avec les corps, Ground et le parcours
   historique. Windows : quatre passent au premier lot ; le lecteur du nouveau
   test échoue sur un vecteur objet lu comme tableau. Après réparation, seuls
   admission/observation sont rejoués, puis admission seule après ajout d'include.
   Linux : cinq passent ; seul admission et sa revue sont rejoués après cet include.
   Les diagnostics initiaux restent conservés, sans passage global déduit.
5. Parcours normal composé : 591 vrais updates pour 591 pas, arrivée et tous
   les contrôles vrais. Les 12 CSV Ground par OS sont identiques au parent ;
   frames, géométrie, événements et scénario procéduraux aussi. Seuls deux temps
   CPU du résumé diffèrent ; aucun gain de performance revendiqué.

Les quatre unités C++ passent leur revue stricte finale. Producteur et deux
fixtures passent la cognitive ; les nouveaux helpers du Runner aussi. La dette
héritée `runLab` reste à 86 sur la source originale et le candidat, seuil 25
inchangé, sans suppression : LINT-002/ARCH-001 restent ouverts.

Les flags sont injectés après une vraie mise à jour, avec vérification du retour
réel et du nombre d'appels. Cela ne qualifie ni une saturation réelle des caches
ni l'état dégradé qu'elle pourrait produire. Wrapping limité à GNU/Itanium 64 bits
et Jolt statique ; autres configurations explicitement skipped. CLI non wrappé,
SDK natif, C ABI et Java inchangés. Physique continue/nette, contacts/mutations
et parcours Engine d'autres corps restent ouverts. Compteur remaining 128/222.

Validation par `tools/test/development.py`, scopes explicites, jobs 2, builds
existants et toolchains conservées. Aucune configuration CMake ni copie SDK.
Linux : sorties vivantes sous `/tmp`, destinations CTest empruntées puis restaurées,
archives vérifiées avant copie et retrait automatique. Preuve compressée d'environ
2,27 Mo pour 18,80 Mo logiques, plafond brut 32 Mio ; nettoyage vérifié dans
`storage.json` : 18 801 329 octets logiques Windows retirés, dont 106 sorties
des seuls contrats Lab. Les trois scratchs Linux ont été retirés ; builds courants
et références physiques conservés, aucune contraction du VHD déduite. Aucune
campagne Java/Studio/benchmark ni nouveau Memcheck Jolt.

`python -X utf8 test/benchmarks/reports/lab-step-receipt-20261029/verify.py --check-source`
contrôle archives, reçus rouges/verts, télémétrie et identités sans reconstruire.
