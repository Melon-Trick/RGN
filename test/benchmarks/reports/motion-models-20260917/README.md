# ARCH-001 — Modèles de mouvement partagés

17 septembre 2026 · Windows ARM64 · Release · LLVM MinGW/Clang 22.
Implémentation : `81fb06b7`, référence conservée : `5e67504a`.

Véhicule, 6-DoF et fonctions hôtes partagent état, commandes, environnement,
résultat, validation et adaptateur de plugin. C++/C/Java exposent les modèles,
leurs configurations complètes et des registres retenus. ABI 1.39 : 159 fonctions,
1 304 octets sur 64 bits, anciens préfixes conservés. Les 38 valeurs physiques
par défaut viennent du même schéma ; aucun terminal de builder n'est nécessaire.
[Contrat et exemples](../../../../docs/motion_models.md).

## Validation finale

| Contrôle | Résultat |
| --- | --- |
| CTest complet | 142/142 |
| CTest minimal | 82/82 |
| Java FFM complet et minimal | Réussite dans les deux profils |
| Parité ABI/configurations | 159 entrées, sept configurations ; garde-fou testé par quatre mutations |
| Spotless et Javadoc | Réussite |
| clang-tidy | Neuf unités modifiées, aucun diagnostic final |
| Non-régression historique | 21/21 comparatifs ; mêmes workloads, baselines, paramètres et seuils |
| Éditeur headless | 24/24 cartes ; scénarios comfort, avoidance, vol, port et mur rejoués |
| Corpus Recast externe | Contrats existants, mondes édités et routes inversées rejoués par CTest |

Le test des modèles compare tous les champs C et C++ pendant 1 000 pas par
intégrateur. Java compare valeurs natives, configurations explicites et builders,
et vérifie aussi une accélération spatiale calculable indépendamment. Les tests
couvrent erreurs, sorties partielles interdites, appels concurrents, registres,
créateur fermé, références résolues, copie/déplacement et fermeture réentrante.

## Échecs conservés et correction du coût

Les reproductions rouges conservent trois défauts : callback échoué transformé
en état vide apparemment valide, paramètres infinis acceptés, durée invalide
C++ transformée en résultat vide. Ils sont désormais refusés explicitement.
L'exporteur du contrat historique 1.7 ajoutait les nouveaux champs dans son rapport :
son filtre est corrigé, sans changer le préfixe ABI. Dix constantes manuscrites
quittent l'inventaire numérique parce qu'elles sont maintenant générées.

Le premier passage complet de cette évolution du schéma conserve **140/142** :
l'inventaire numérique non actualisé et `ground-streaming` à **691,909 ms**, pour
un plafond de **320 ms**. Le passage comparatif conserve ensuite **19/21** :
`volume-query` dépasse son seuil de 0,269 ms et `advanced-runtime` de 0,099 ms.
Ces refus ne sont ni supprimés, ni transformés en réussites par un nouveau seuil.

Le benchmark existant `advanced-runtime` exécute 100 000 pas de chaque modèle.
Les nouveaux contrôles répétaient la validation de paramètres possédés à chaque
pas. Cette validation est désormais calculée à la construction et suit les
copies/affectations. Les états, commandes, environnements et sorties restent
contrôlés à chaque appel ; les tests de déplacement vérifient l'invalidation
explicite du véhicule source. Le déroulage du contrôle des flottants seul
n'avait pas supprimé ce coût ; sa mesure est conservée également.

Après correction, une campagne complète indépendante passe les 21 comparatifs
avec huit paires alternées et contrôles référence/référence. Médianes de durée
processus : `advanced-runtime` **45,06 → 47,75 ms**, `volume-query`
**49,72 → 49,33 ms**, `ground-streaming` **337,27 → 342,64 ms**. Ce ne sont pas
uniquement les durées du noyau. Le temps interne `query_total_ms` de Ground est
**213,16 → 218,77 ms** ; les 142 contrats passent aussi leur plafond absolu.
Le coût supplémentaire de validation reste mesuré : aucune accélération globale
n'est revendiquée. L'origine du pic initial n'est pas établie ; REG-002 reste ouvert.

## Duplication et preuves

L'audit AST final couvre 954 fichiers et 5 362 méthodes ; 108 fichiers signalent
une limite de parsing et ne prouvent pas une absence de défaut. Aucun nouveau
corps substantiel exact de production n'est détecté. Les trois nouveaux groupes
normalisés Java rapprochent les fabriques typées et deux lecteurs de structures
différentes ; ils ne représentent pas trois algorithmes dupliqués. PMD exact ne
signale aucun groupe touchant les fichiers modifiés ; jscpd trouve zéro clone
sur 722 fichiers. La rétention des callbacks et l'adaptateur de plugin remplacent
les anciens blocs copiés. Ce lot ne certifie pas zéro code mort global.

[evidence.zip](evidence.zip) conserve logs, rapports initiaux et finaux, reproductions rouges,
corpus natif, campagne éditeur, référence des 130 binaires vérifiés, patch du
commit et empreintes SHA-256. Les gros tableaux d'inspection de la campagne sont
omis des copies compactes avec l'empreinte de l'original ; slalom et spirale de vol
conservent aussi leurs rapports complets. L'archive est vérifiée par CRC et par
chaque empreinte du manifeste.

![Traces natives et vitesses](motion-models.png)

La figure provient du CSV natif ; Python dessine les résultats sans simuler la
physique. Les trois axes spatiaux ont la même échelle et la légende décrit les
modèles. Reproduction, après compilation :

```powershell
ctest --test-dir build/Windows/native-dev -C Release -R motion-model-api --output-on-failure
python tools/visualization/render_motion_models.py --input build/Windows/native-dev/motion-model.csv --output test/benchmarks/reports/motion-models-20260917/motion-models.png --configuration "Windows ARM64 · Release"
python test/benchmarks/reports/jump-range-20260916/compare.py build/Windows/motion-model-reference-5e67504a build/Windows/native-dev "$env:TEMP/bts-motion-model-replay"
```

ARCH-001 reste ouvert : providers/planners hôtes, loaders Volume/Surface,
archives et consommation des modèles par le runner éditeur. Le registre de
dynamique ne s'installe pas implicitement dans Engine et les callbacks ne sont
pas sérialisables en scènes. Contact complet, mémoire transversale, identités
sémantiques et corps Surface restent KIN-001/PUB-001/SEM-001/SURF-001.
Aucune validation Linux/macOS de ce lot n'est revendiquée.

Archive : 1 482 artefacts, 6 081 156 octets. SHA-256 :
`5ecf92dccb5e7b4847479ee0c8bd93bc321661c9d569f1a66c66cfae6a657899`.
