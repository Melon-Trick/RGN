from pathlib import Path
import json

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
report = 'test/benchmarks/reports/ground-capsule-reservations-20261016/README.md'
assert json.loads((OUT / 'oracle-recheck.json').read_text())['passed']
addition = ('Capsules réservées :37scènes/296arrivées par plateforme Windows/Linux,hauteurs0,8/1,2m, '
            'trois dynamiques et fenêtres10/20s explicites ;recherche1s/64Mio,observation60s. '
            'Six contrats Windows et37replays Linux,oracle limité avec contrôles négatifs et74relectures finales passent. '
            'Le mode réactif seul reste9/18 à entrées historiques identiques ;parité de ces combinaisons C/Java, '
            'corps mixtes/inclinés et physique hôte encore ouverts. ')
for name in ('docs/HANDOFF.md', 'strat.md'):
    path = ROOT / name
    text = path.read_text(encoding='utf-8')
    prefix = '../' if name.startswith('docs/') else ''
    old = ('Prochaine action : progression des foules réactives et capsules verticales sous leur contrat physique ; '
           'les grands refus Ground à seize restent ouverts.')
    assert old in text, name
    text = text.replace(old, addition + '[Qualification bornée des capsules](' + prefix + report + '). '
                        'Prochaine action :blocages réactifs et ordre d’accès ;les grands refus Ground à seize restent ouverts.', 1)
    path.write_text(text, encoding='utf-8', newline='\n')

path = ROOT / 'remaining.md'
text = path.read_text(encoding='utf-8')
start = text.index('- [ ] Améliorer la progression des approches/attentes Ground, puis les capsules')
end = text.index('- [ ] Réduire les arrêts de réorganisation', start)
text = text[:start] + (
    '- [x] Qualifier le placement réservé pour les capsules verticales égales sur Ground plat :\n'
    '  37 scènes à huit, 296 arrivées par plateforme Windows/Linux, deux hauteurs,\n'
    '  trois dynamiques, deux transformations et trois ordres ; fenêtres 10/20 s\n'
    '  choisies dans les fixtures, recherche 1 s/64 Mio, observation jusqu’à 60 s.\n'
    '  Six contrats Windows, contrôles négatifs et 74 relectures de l’oracle final ;\n'
    '  aucun code natif, défaut, seuil ou ancien délai de test modifié.\n'
    '  [Quatre catégories et limites](' + report + ').\n'
    '- [ ] Améliorer la progression réactive Ground et l’ordre d’accès. Le rejeu\n'
    '  des capsules sans réservations reste 9/18, avec les mêmes entrées historiques.\n'
    '  Les neuf blocages locaux des matrices18/27, six flux réactifs lents à quatre\n'
    '  et variantes sphériques29/36 restent ouverts, sans nouveau rejeu complet.\n'
    '  Les refus à seize persistent (40/54 historique,42/54 sous fenêtre5s).\n'
    '  Parité C/Java des nouvelles combinaisons de capsules, corps inclinés/mixtes,\n'
    '  axes disjoints et physique hôte à qualifier ; aucun quota produit relevé.\n'
    '  [Capsules et paramètres](' + report + '), '
    '[limites réactives](test/benchmarks/reports/ground-intent-continuation-20261015/README.md).\n'
) + text[end:]
path.write_text(text, encoding='utf-8', newline='\n')

path = ROOT / 'tickets.md'
lines = path.read_text(encoding='utf-8').splitlines()
for i, line in enumerate(lines):
    if line.startswith('| [PLAN-001]'):
        lines[i] = ('| [PLAN-001](debt.md#plan-001) | fonctionnalité | Partiel | '
                    'Affectation :travail−7,46%,mêmes plan/états/mémoire ;capsules réservées37/37,296arrivées par plateforme Windows/Linux,6contrats Windows | '
                    'Réactif capsules9/18 inchangé ;refus à seize persistants. Qualifier C/Java des nouvelles combinaisons,'
                    'corps mixtes/inclinés et progression réactive ;incrémental,formations,GPU partiels | '
                    '[Capsules et limites](' + report + '), [coûts et anciens benchmarks](test/benchmarks/reports/assignment-zero-potentials-20261016/README.md) |')
    elif line.startswith('| [ARCH-001]'):
        lines[i] = line.replace('| Partiel | ', '| Partiel | Oracle de capsules distinct du runner :préconditions explicites,projection exacte empruntant l’audit commun ;parité C/Java des nouvelles combinaisons encore ouverte. ', 1)
path.write_text('\n'.join(lines) + '\n', encoding='utf-8', newline='\n')

path = ROOT / 'debt.md'
lines = path.read_text(encoding='utf-8').splitlines()
for i, line in enumerate(lines):
    if line.startswith('| Foules locales Ground |'):
        lines[i] = ('| Foules locales Ground | Capsules réservées :37/37,296arrivées par plateforme Windows/Linux ;'
                    'fenêtres10/20s,recherche1s/64Mio,observation60s,aucun défaut modifié. '
                    'Capsules réactives9/18 inchangé ;corps inclinés/mixtes et parité C/Java des nouvelles combinaisons ouverts. '
                    'Refus à seize persistants ;travail réduit de7,46% dans le lot précédent sans modifier ses plans | '
                    '[Quatre catégories et limites](' + report + '), [coûts](test/benchmarks/reports/assignment-zero-potentials-20261016/README.md) |')
text = '\n'.join(lines) + '\n'
text = text.replace('L’oracle de foule reste à qualifier pour boîtes, corps inclinés et dimensions mixtes ; capsules verticales uniquement sous preuve de recouvrement.',
                    'L’oracle de foule refuse boîtes, corps inclinés, modèles/actions et dimensions mixtes ; '
                    'capsules verticales égales sur Ground plat sous preuve globale de recouvrement :37scènes/296arrivées '
                    'par plateforme,6contrats Windows et74relectures finales. Parité C/Java des nouvelles combinaisons et '
                    'autres corps encore à qualifier. [Preuves](' + report + ').', 1)
path.write_text(text, encoding='utf-8', newline='\n')
print('five current tracking entries updated', flush=True)
