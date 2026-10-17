# Ground : raffinement de réserve rejeté, garde de progression conservé

17 octobre 2026, base `2cca7738`, rangement indépendant livré dans `50b5a1c9`.
**Aucun changement du noyau numérique n'est intégré.** Le candidat certifie
davantage d'intervalles sûrs mais dégrade la progression du grand cas Ground.
Le patch et ses sources sont conservés comme expérience rejetée ; aucun helper
C++ inutilisé, mode, ABI, défaut, rayon ou quota ajouté à la production.

## Résultat déterminant

Même scène à 64, grille explicite et préparation 3 Mio ; observation 3600 pas après
alerte, mode de lissage choisi explicitement. Les audits balayés sont positifs
dans les quatre runs ; **tous les verdicts de navigation restent en échec**.

| Mode | Événements avant → candidat | Fins observées avant → candidat | Non terminés avant → candidat |
| --- | --- | --- | --- |
| Hermite 1 | 36 → 36 | 38 → 38 | 26 → 26 |
| Spline naturelle 9 | 38 → 37 | 58 → 46 | 6 → 18 |

Les premières différences de position apparaissent aux pas 549 et 467
respectivement ; conserver des compteurs finaux n'implique pas des traces identiques.
Le raffinement élargit l'ensemble des continuations jugées sûres et modifie les
choix du contrôleur collectif. La sécurité d'une continuation ne prouve ni
l'arrivée, ni une progression supérieure à celle de l'ancien choix. L'égalité
des contacts géométriques et les petits cas réussis ne couvrent pas ce risque.

Le nouveau port de validation `campaign.outcomes.assess_outcome_progress` refuse
indépendamment toute baisse des événements ou des fins observées. Le caller
vérifie même cohorte, configuration et horizon ; cohortes vides/inégales et
observations manquantes sont refusées. Un gain dans un compteur ne compense
pas une perte dans l'autre. Aucun verdict, événement ou première alerte n'est
réécrit ; l'audit de sécurité reste séparé. Comparaison O(n+m), mémoire auxiliaire
O(1) pour les listes/dictionnaires décodés ; entrées non retenues ni modifiées.

## Cinq catégories et leurs limites

1. **Géométrie du candidat** : régression initiale et fixture finale rouges sur
   l'ancien SDK ; 96 variantes positives sur le candidat, 36 anciennes variantes
   de capsules, contacts/pénétrations/croisements/quota/annulation conservés.
   Témoin natif : écart 100,0166 µm, réserve globale 228,8818 µm et locale 7,6294 µm ;
   certificat refusé→accepté, travail 1→5. Coefficient 32ε et deux réserves inchangés.
2. **Calcul et architecture** : géométrie relative préparée par valeur, sans
   allocation, témoin différé ; O(1) par requête, O(K) pour K intervalles, scans
   globaux O(P+Q) distincts. Commentaires détaillés conservés dans le patch rejeté.
   GCC 13/Clang 22 ASan/UBSan ciblés et clang-tidy strict passent ; SDK restant
   non instrumenté. 1 200 000 comparaisons par compilateur sous quatre FENV donnent
   les mêmes résultats/bits de témoins que l'ancien port, sans qualifier les
   drapeaux d'exception flottante ni la progression.
3. **Consommateurs du candidat** : 102/103 contrats Linux, unique refus ancien
   d'organisation corrigé séparément, puis 11/11 ciblés ; 42/42 Windows et Java
   FFM/publication. Corpus Recast édité aller/retour, familles 2/3/9 et anciens
   consommateurs retenus. Huit catalogues CBS bornés/192 arrivées passent.
   Ces résultats ne qualifient pas le candidat pour la progression à 64.
4. **Contre-épreuve opérationnelle et garde livré** : quatre replays natifs,
   même scène/horizon, événements et fins distingués. Le nouveau garde accepte
   le compteur conservé du mode 1 et refuse les deux pertes du mode 9. Sept
   nouveaux tests complètent les 14 contrats Python antérieurs : 21/21 Windows
   et 21/21 Linux. Version restaurée : 14/14 CTests Windows et FFM/publication,
   puis 4/4 ciblés après revue finale du CLI. Aucun algorithme natif modifié.
5. **Benchmarks et profils du candidat** : 21 contrats historiques passent,
   19/21 binaires sont identiques à la référence. Comparatifs : 17 `passed`, trois
   `inconclusive`, un `limit_exceeded` ; aucune qualification temporelle retenue.
   Un contrôle Python a chevauché la boucle de mesure : campagne entière non
   qualifiée, sans convertir ces refus en succès ni changer les seuils. Deux
   profils CPU 499 Hz/DWARF64K à 16, sans perte signalée ni symbole inconnu,
   conservent leurs faits/compteurs face à leur run non profilé. 16 arrivées et
   953 pas par rôle ; 502519→502521 contrôles de paires entre rôles. Attribution
   uniquement, aucun gain CPU global revendiqué.

## Autres essais privés écartés

Depuis le checkpoint bloqué, des routes spatiales retrouvent trois terminaisons
supplémentaires sur six, sans qualifier la scène initiale. Les sommets médians
améliorent la représentation sans fournir trois arrivées restantes. Un passage
mesuré à 46,916 µm entre corps garés reste inférieur à la réserve native locale.
Un contrôleur isolé le traverse en 98 pas en omettant le certificat collectif ;
le même contrôleur sous admission native reste arrêté. Cette isolation n'est
pas une réussite de production et la protection n'est pas réduite.

La continuation jusqu'au bout ne fournit aucune arrivée et refuse le groupe
au 56e pas (`forecastRejected`). Support composite non admis au ledger, graphes
privés et surcharge de stratégie ne sont pas intégrés. Le premier pilote avait
une version de source antérieure : sa source finale ne reproduit pas exactement
ce premier binaire. Sources, commandes, résultats et limites restent distincts.

## Suite

Les premières décisions divergent avant le premier arrêt historique ; l'accès
terminal n'est donc pas la seule décision à examiner. Reprendre l'orchestration
collective et son critère de progression, puis l'ordre d'accès/occupation des
buts, sous contrats natifs partagés et budgets utilisateur. Une source sans
contrôleur promet l'immobilité : la faire céder exige une intention explicite.
Ne pas compenser le problème par une marge plus faible, un but changé ou une
exception de scène. Rejouer les contre-exemples conservés et les anciens succès.

Neuf limites locales, grandes réservations, parité C/Java à huit et autres
obligations PLAN-001 restent ouvertes. CBS borné conserve son périmètre accepté ;
les huit grands optimums exacts n'en redeviennent pas un critère de clôture.

![Progression observée : candidat écarté](progress.png)

Même échelle ; gris : terrain/régions finales ; vert : arrivée sans alerte ;
rouge : alerte conservée ; orange : non terminé. Les compteurs portent sur
les fins au repos, sans effacer les alertes. Image native inspectée.

![Témoin géométrique du candidat écarté](witness.png)

Bleu : mobile ; orange : stationnaire ; zone pâle : intervalle comparé.
Les distances proviennent des noyaux natifs. Le certificat positif local ne
qualifie pas la progression collective ; ce candidat reste non intégré.

[Profil référence](reference-flamegraph.png) · [Profil candidat écarté](candidate-flamegraph.png).
Largeur : part CPU échantillonnée ; hauteur : pile d’appels, couleurs : symboles.
Les deux images sont inspectées ; attribution sur le cas à 16 seulement.

[Qualification](qualification.json), [index SHA256](evidence-index.json),
[rapports natifs, sources/patch rejetés, commandes et logs](evidence.tar.xz).
Les anciens refus de compilation des producteurs et le premier argument de
rendu incorrect restent conservés. Le scan Git WSL en lecture a été arrêté ;
Git Windows confirme l’absence de diff des sources natives/configuration/Java.

Après extraction de l’archive dans un nouveau dossier, rejouer le refus sans
reconstruire le candidat :

```sh
python tools/editor/compare_crowd_progress.py build/rejected-evidence/replays/reference/9/report.json build/rejected-evidence/replays/candidate/9/report.json --output build/rejected-evidence/progress.json
```

Code attendu : 1. Les producteurs C++ historiques exigent leurs sources et
SDK gelés ; le patch est une expérience rejetée, pas une modification à reprendre sur main.



Témoin optionnel depuis les sorties natives extraites :

```sh
python tools/visualization/render_interval_reserve.py build/rejected-evidence/witness/reference.json build/rejected-evidence/witness/candidate.json build/rejected-evidence/witness.png
```

Archive relue et vérifiée individuellement : 889 fichiers, 4454228 octets ; SHA256 `bbfad00985122ece144944e608f1ab0659905d3509595a7402fd7af7099da1e8`.
