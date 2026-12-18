// What upstream itself does while a primitive's vectors are evaluated (numeric decisions 30 and 32): which blocks of
// its functions run, and which operand `Math.min` and `Math.max` give back. Nothing of upstream's conditions is
// restated; a branch is covered because upstream was seen to take it.
import {Session} from 'node:inspector';
import {NUMERIC_MODULES} from './upstream_modules.mjs';

const EXTREMES = ['min', 'max'];

/** Runs `evaluate` under precise block coverage, and answers with the coverage of the numeric modules' scripts. */
function coverageOf(evaluate) {
    const session = new Session();
    session.connect();
    // A session of this process answers each call before `post` returns.
    const post = (method, params) => {
        let answer;
        session.post(method, params, (error, result) => {
            if (error) throw error;
            answer = result;
        });
        return answer;
    };
    post('Profiler.enable');
    post('Profiler.startPreciseCoverage', {callCount: true, detailed: true});
    try {
        evaluate();
        return post('Profiler.takePreciseCoverage').result.filter(script => NUMERIC_MODULES.includes(script.url));
    } finally {
        post('Profiler.stopPreciseCoverage');
        post('Profiler.disable');
        session.disconnect();
    }
}

/** Runs `evaluate` with `Math.min` and `Math.max` recording which of two operands each call gave back. */
function extremeSidesOf(evaluate) {
    const originals = Object.fromEntries(EXTREMES.map(name => [name, Math[name]]));
    const taken = new Map(EXTREMES.map(name => [name, new Set()]));
    for (const name of EXTREMES) {
        Math[name] = (...operands) => {
            const result = originals[name](...operands);
            if (operands.length === 2) {
                if (Object.is(result, operands[0]) && !Object.is(result, operands[1])) taken.get(name).add('first');
                if (Object.is(result, operands[1]) && !Object.is(result, operands[0])) taken.get(name).add('second');
            }
            return result;
        };
    }
    try {
        evaluate();
    } finally {
        for (const name of EXTREMES) Math[name] = originals[name];
    }
    return taken;
}

/** The blocks of each named function that no call reached, and the functions that no call reached at all. */
function unreachedBlocks(scripts, names) {
    const functions = scripts.flatMap(script => script.functions);
    return names.flatMap(name => {
        const found = functions.filter(held => held.functionName === name);
        if (found.length === 0) return [`${name} never called`];
        const unreached = found.flatMap(held => held.ranges).filter(range => range.count === 0);
        return unreached.length === 0 ? [] : [`${unreached.length} blocks of ${name} never run`];
    });
}

/**
 * Evaluates, and answers with what it did not reach: each named function's blocks, and each side of `Math.min` and
 * `Math.max` that no two-operand call gave back. Empty: every branch was taken.
 */
export function unreachedBy(evaluate, names) {
    let sides;
    const scripts = coverageOf(() => {
        sides = extremeSidesOf(evaluate);
    });
    const unreachedSides = EXTREMES.flatMap(name => ['first', 'second']
        .filter(side => !sides.get(name).has(side) && sides.get(name).size > 0)
        .map(side => `Math.${name} never gave its ${side} operand`));
    return [...unreachedBlocks(scripts, names), ...unreachedSides];
}
