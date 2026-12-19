// The geometry data's cases, in the corpus's order and then the exhibits' (geometry proof decision 3), each solved by
// upstream and given the queries of its kind. A case's id and its place in the index are the corpus's:
// `<suite>_<name>`.
import {gatherCases} from './corpus.mjs';
import {exhibitCases} from './geometry_exhibits.mjs';
import {
    argumentPlan, exhibitPlan, factsOf, incompletePlan, joinedPlans, rosterPlan, sweepPlan,
} from './geometry_plan.mjs';
import {answerOrRefusal} from './solve_record.mjs';

const ROSTER_SUITES = new Set(['single', 'weighted', 'holed']);
const SWEEP_PREFIX = 'sweep_';

/** What a completely solved case of each kind is asked, from upstream's facts about it. */
const COMPLETE_PLANS = {
    roster: facts => rosterPlan(facts),
    sweep: facts => sweepPlan(facts),
    exhibit: (facts, {offsets}) => exhibitPlan(offsets(facts.maxOffset)),
};

function kindOf({item, result, offsets}) {
    if (!result.complete) return 'incomplete';
    if (offsets !== undefined) return 'exhibit';
    if (ROSTER_SUITES.has(item.suite)) return 'roster';
    if (item.suite.startsWith(SWEEP_PREFIX)) return 'sweep';
    throw new Error(`the suite ${item.suite} has no queries`);
}

/**
 * Each item solved by `solveSkeleton`, as `{item, result, kind, offsets}`; a case that upstream refuses is not here,
 * having no result to read. A merged result has no solver context and is no case (geometry 11).
 */
export function solveGeometryCases(upstream, items) {
    const solves = items.flatMap(({item, offsets}) => {
        const solved = answerOrRefusal(upstream, item,
            ({vertices, options}) => upstream.core.solveSkeleton(vertices, options));
        if ('refusal' in solved) return [];
        if (solved.answer.context === null) throw new Error(`${item.suite}_${item.name} solved without a context`);
        return [{item, result: solved.answer, offsets}];
    });
    return solves.map(solve => ({...solve, kind: kindOf(solve)}));
}

const isFirstCleanSingle = ({item, kind}) => kind === 'roster' && item.suite === 'single' && item.roster === 'clean';

/** Whether a case is not a sweep cell, the cases a run too slow to solve the sweep is given. */
export const isUnswept = ({suite}) => !suite.startsWith(SWEEP_PREFIX);

/**
 * Every case that `wanted` takes, with its kind, and a flag on the one that is also asked the argument queries.
 * `wanted` is given each corpus item and each exhibit's, before it is solved.
 */
export function gatherGeometryCases(upstream, wanted = () => true) {
    const solved = solveGeometryCases(upstream, [
        ...gatherCases(upstream).map(item => ({item})),
        ...exhibitCases(),
    ].filter(({item}) => wanted(item)));
    const unsolved = solved.find(({offsets, kind}) => offsets !== undefined && kind !== 'exhibit');
    if (unsolved !== undefined) throw new Error(`the exhibit ${unsolved.item.name} did not solve completely`);
    const hostile = solved.find(isFirstCleanSingle);
    if (hostile === undefined) throw new Error('the corpus has no clean case of single that solved completely');
    return solved.map(held => ({...held, hostile: held === hostile}));
}

/** The queries of a case, from `core`'s facts about its result. */
export function planOf(core, geometryCase) {
    if (geometryCase.kind === 'incomplete') return incompletePlan();
    const facts = factsOf(core, geometryCase.result);
    const plan = COMPLETE_PLANS[geometryCase.kind](facts, geometryCase);
    return geometryCase.hostile ? joinedPlans(plan, argumentPlan(facts)) : plan;
}

/** The completely solved cases of the three roster suites: where upstream's strips are observed (decision 5). */
export const rosterGeometryCases = upstream => solveGeometryCases(upstream,
    gatherCases(upstream).filter(({suite}) => ROSTER_SUITES.has(suite)).map(item => ({item})))
    .filter(({kind}) => kind === 'roster');
