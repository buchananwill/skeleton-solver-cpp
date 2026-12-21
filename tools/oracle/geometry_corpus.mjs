// The geometry data's cases, in the corpus's order and then the exhibits' (geometry proof decision 3), each solved by
// upstream and given the queries of its kind. A case's id and its place in the index are the corpus's:
// `<suite>_<name>`.
import {CASE_NAMING, ROSTER_SUITES, SWEEP_PREFIX, gatherCases} from './corpus.mjs';
import {exhibitCases} from './geometry_exhibits.mjs';
import {namingCase, solveOrRefusal} from './solve_record.mjs';

const isRosterSuite = suite => ROSTER_SUITES.includes(suite);
const isSweepSuite = suite => suite.startsWith(SWEEP_PREFIX);
const isExhibit = ({offsets}) => offsets !== undefined;

function kindOf(solve) {
    const {item, result} = solve;
    if (!result.complete) return 'incomplete';
    if (isExhibit(solve)) return 'exhibit';
    if (isRosterSuite(item.suite)) return 'roster';
    if (isSweepSuite(item.suite)) return 'sweep';
    throw new Error(`the suite ${item.suite} has no queries`);
}

/**
 * Each item solved by `solveSkeleton`, as `{item, result, kind, offsets}`; a case that upstream refuses is not here,
 * having no result to read. A merged result has no solver context and is no case (geometry 11).
 */
function solveGeometryCases(upstream, items) {
    const solves = items.flatMap(({item, offsets}) => {
        const solved = solveOrRefusal(upstream, item);
        if ('refusal' in solved) return [];
        namingCase(item, () => {
            if (solved.answer.context === null) throw new Error('solved without a context');
        }, CASE_NAMING);
        return [{item, result: solved.answer, offsets}];
    });
    return solves.map(solve => ({...solve, kind: kindOf(solve)}));
}

const isCleanSingle = ({item, kind}) => kind === 'roster' && item.suite === 'single' && item.roster === 'clean';

/** Whether a case is of no sweep suite: the cases that a run too slow to solve the sweep is given. */
export const isUnswept = ({suite}) => !isSweepSuite(suite);

/** Whether a file of the geometry data, by its path under its directory, is one that such a run writes alike. */
export const isUnsweptFile = path => path !== 'index.txt' && isUnswept({suite: path.split('/')[0]});

/**
 * Every case that `wanted` takes, with its kind, and a flag on the one that is also asked the argument queries.
 * `wanted` is given each corpus item and each exhibit's, before it is solved.
 */
export function gatherGeometryCases(upstream, wanted = () => true) {
    const items = [...gatherCases(upstream).map(item => ({item})), ...exhibitCases()]
        .filter(({item}) => wanted(item));
    const solved = solveGeometryCases(upstream, items);
    // An exhibit that upstream refused is not among the solved, so the items are what is held to them.
    const exhibited = new Set(solved.filter(({kind}) => kind === 'exhibit').map(({item}) => item));
    const unsolved = items.find(held => isExhibit(held) && !exhibited.has(held.item));
    if (unsolved !== undefined) throw new Error(`the exhibit ${unsolved.item.name} did not solve completely`);
    const hostile = solved.find(isCleanSingle);
    if (hostile === undefined) throw new Error('the corpus has no clean case of single that solved completely');
    return solved.map(held => ({...held, hostile: held === hostile}));
}

/**
 * The completely solved cases of the roster's suites: where upstream's strips are observed (geometry proof decision 5).
 * None is flagged for the argument queries, so the sites hold no direction that only those would add.
 */
export const rosterGeometryCases = upstream => solveGeometryCases(upstream,
    gatherCases(upstream).filter(({suite}) => isRosterSuite(suite)).map(item => ({item})))
    .filter(({kind}) => kind === 'roster');
