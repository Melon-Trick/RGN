# PLAN-001 — campagnes et dégagements, 1er octobre 2026

## Référence avant modification du comportement

`b1986c6d`, Windows ARM64 Release, profil `editor-campaign` : **24/24 scènes**
réussies, politiques de qualité inchangées, 38,39 s pour la boucle complète.
Les scènes comprennent Ground, Volume, obstacles, sauts, chutes, échelles,
escalade et évitement. Ce résultat ne couvre pas les foules diagnostiques 15/27.

Le [résumé compact](catalog-baseline.json) conserve les empreintes des scènes,
du programme, des rapports natifs et de l'archive locale. Les rapports complets
restent dans le ZIP indiqué, sans recopier ses 28 Mo dans Git.

```powershell
python tools/test/development.py --scope editor-campaign
python tools/test/test_development.py
```

Les six contrats Python du sélecteur de développement passent. Aucun ticket clos.
Les prototypes non validés ne sont pas des corrections livrées.
