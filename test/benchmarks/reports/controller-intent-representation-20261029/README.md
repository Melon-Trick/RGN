# Préserver une approche déjà représentable — KIN-001 / ARCH-001

Le cas cartésien dense128, reproduit sur `773ccfa6`, refusait son pas519
après dépassement de l’endpoint final. Le certificat détectait correctement une
sortie imminente du support. En amont, la correction numérique sur un rayon
commun amplifiait la composante longitudinale pour rendre visible un résidu
latéral sous la résolution float : elle effaçait le ralentissement préparé.
L’hypothèse d’un nouveau contrat de jonction intermédiaire n’est donc pas
nécessaire pour ce défaut identifié.

Le contrôleur partage maintenant un helper privé entre préparation ordinaire
et terminale : conserver une vitesse qui produit déjà un déplacement ; réserver
la correction sur son rayon au déplacement entièrement perdu par arrondi.
La réparation cartésienne partielle reste après filtrage, sous les certificats
existants de dérivées et de support. Le suivi orienté garde son rayon demandé.
`TrackingIntent` produit Candidate ; le certificat, l’admission et l’autorité
d’exécution gardent leurs propriétaires. Aucun type public, mode, ABI, défaut,
quota, retry ou capture de pose supplémentaire. Le helper pur ne retient rien
et n’alloue pas ; ses bornes sont commentées dans l’implémentation.

Les preuves conservées couvrent cinq catégories :

1. **Préparation avant/après.** Même source immuable,192 variantes de repère,
   échelle, cadence, densité, sens, orientation et résidu ULP. Ancien contrôleur :
   80 amplifications, dont40 en mouvement orienté ; correctif : zéro. Le build
   du témoin rouge passe ; son seul test échoue sur ces assertions.
2. **Parcours natifs directs.** Seize CTests sélectionnés par OS,576 approches
   ancrées, quatre familles de96 parcours avec192 arrêts/reprises chacune,
   48 refus de contact inévitable par famille, certificats de préfixe et suivi
   historiques conservés. Le probe original atteint le repos en598 commandes,
   contre520 observations finissant sur le refus519 avant correction.
3. **Consommateur Recast.** Huit paires de routes, monde original/édité par
   reconstruction et deux sens :32 cas par OS,24 arrivées conservées, mêmes
   scènes, routes et statuts. Quatre longueurs d’exécution changent, sans perte
   d’arrivée : `recast-5-0-0`, `recast-5-1-0`, `recast-7-1-0`, `recast-7-1-1`.
   Les CSV consécutifs vérifient V/A/J avec valeurs binary32 et normes élargies,
   sans epsilon ; les cas sans route n’ont pas de frame physique à qualifier.
   Huit résumés historiques arrondissent leur norme float à3.000000238 pour
   une borne3 ; le calcul élargi des composantes reste sous3, avant et après.
4. **Hôte physique et contre-exemples.** Le linéaire garde7 refus et5 plafonds,
   une arrivée de segment mais zéro aller-retour complet sur12. Les deux autres
   préparateurs gardent24 arrivées et12/12 allers-retours chacun, par OS.
   Le probe optionnel `--seam-only` reste rouge :36 blocages/72 par OS.
   Aucun refus transformé en passage, aucun plafond ou certificat assoupli.
5. **Architecture, revue et ressources.** Seulement deux C++ modifiés,
   follower et contrats privés inchangés ; GCC Windows avec warnings en erreurs,
   revue stricte et cognitive Clang22 des deux unités sous Linux sans diagnostic.
   Pas de revue Clang Windows, de campagne Java/CBS ou de qualification globale.
   Arbres configurés réutilisés ; rapports Linux vivants sous `/tmp`, copie
   compressée vérifiée puis retrait. Maximum de collecte128MiB par campagne ;
   ces limites d’outillage ne modifient aucun budget de navigation.

![Vitesse observée avant et après](arrival-speed.png)

Orange : référence jusqu’au refus ; turquoise : correctif jusqu’au repos.
Intégrateur cartésien natif, sans Jolt ; configuration et plafond utilisateur
figurent sur l’image. Les597 intervalles observés du candidat excluent l’état
initial ; la dernière des598 commandes relâche l’accélération à vitesse nulle.
Cette figure n’est pas une mesure de performance. Rendu avec l’outil existant
`tools/visualization/render_tracking_speed.py`, matplotlib3.6.3/numpy1.26.4
disponibles sous WSL ; aucune dépendance installée.

`qualification.json` identifie les sources, reçus, empreintes et archive.
`evidence.tar.xz` conserve les sources originales/finales, commandes, rouge/vert,
16 résultats par OS, traces, revues, comparaisons et manifeste SHA256. Les trois
binaires/objets privés reconstructibles sont inventoriés avant retrait, sans
dupliquer des SDK. `verify.py` vérifie les archives et recalcule les bornes des
64 CSV Recast contre les profils et la référence conservée :

```powershell
python -X utf8 test/benchmarks/reports/controller-intent-representation-20261029/verify.py --check-source
```

Les contacts/support de l’hôte, mutations après publication, autres corps,
dynamique nette et limites ci-dessus restent ouverts. Examiner les contrats
`NavigationDrivenForecast`/`INavigationMotionModel` avant de proposer une API.
Compteur remaining inchangé :128/222 ; ce lot ferme un défaut reproduit,
pas une garantie générale de progression ou de physique.

Après archivage et vérification des empreintes,100 862 381 octets logiques
Windows ont été retirés : propriétaire fermé et81 sorties générées, dont les
trois binaires/objets privés inventoriés. Archive conservée :10 110 424 octets.
Les arbres configurés et références physiques/historiques restent en place.
Audit WSL final : aucun `/tmp/rgn-intent-progress-*` ni `/tmp/rgn-intent-plot-*`.
Ces nombres ne prétendent pas mesurer une réduction du disque virtuel WSL.
