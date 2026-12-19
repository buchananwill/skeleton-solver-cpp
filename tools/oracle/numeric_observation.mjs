// What upstream itself does while a primitive's vectors are evaluated (numeric decisions 30 and 32): which blocks of
// its functions run, and which operand `Math.min` and `Math.max` give back. Nothing of upstream's conditions is
// restated; a branch is covered because upstream was seen to take it.
import {Session} from 'node:inspector';
import {isNumericScript} from './upstream_modules.mjs';

const EXTREMES = ['min', 'max'];

/**
 * Runs `run` under one session of precise block coverage. `load(math)` is called inside it and gives what is observed,
 * compiled there and reading `math` as its `Math`: V8 reports the blocks of the functions that it compiles while such a
 * session is open, and drops them when it closes. `run` is handed what `load` gave, and `unreachedBy(evaluate, names)`,
 * which evaluates and answers with what that evaluation alone did not reach: each named function's blocks, and each
 * side of `math.min` and `math.max` that no two-operand call gave back. Empty: every branch was taken.
 */
export function underObservation(load, run) {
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
    const take = () => post('Profiler.takePreciseCoverage').result
        .filter(script => isNumericScript(script.url));
    post('Profiler.enable');
    post('Profiler.startPreciseCoverage', {callCount: true, detailed: true});
    try {
        // An object of its own, so that recording its extremes changes nothing that another caller reads.
        const math = Object.create(Math);
        return run(load(math), (evaluate, names) => {
            const sides = recordingSides(math);
            // Taking resets the counts.
            take();
            evaluate();
            return [...unreachedBlocks(take(), names), ...unreachedSides(sides)];
        });
    } finally {
        post('Profiler.stopPreciseCoverage');
        post('Profiler.disable');
        session.disconnect();
    }
}

/**
 * Makes `math.min` and `math.max` record which of two operands each call gave back, `tied` where both were the same
 * value, and answers with the record.
 */
function recordingSides(math) {
    const taken = new Map(EXTREMES.map(name => [name, new Set()]));
    for (const name of EXTREMES) {
        math[name] = (...operands) => {
            const result = Math[name](...operands);
            if (operands.length === 2) {
                const isFirst = Object.is(result, operands[0]);
                const isSecond = Object.is(result, operands[1]);
                if (isFirst && !isSecond) taken.get(name).add('first');
                if (isSecond && !isFirst) taken.get(name).add('second');
                if (isFirst && isSecond) taken.get(name).add('tied');
            }
            return result;
        };
    }
    return taken;
}

/** Each side that an extreme with a two-operand call, a tie included, never gave. */
const unreachedSides = sides => EXTREMES.flatMap(name => ['first', 'second']
    .filter(side => !sides.get(name).has(side) && sides.get(name).size > 0)
    .map(side => `Math.${name} never gave its ${side} operand`));

/**
 * The blocks of each named function that no call reached, the functions that no call reached at all, and those whose
 * blocks V8 did not report, of which nothing is known.
 */
function unreachedBlocks(scripts, names) {
    const functions = scripts.flatMap(script => script.functions);
    return names.flatMap(name => {
        const found = functions.filter(held => held.functionName === name);
        if (found.length === 0) return [`${name} never called`];
        if (!found.every(held => held.isBlockCoverage)) return [`no block coverage of ${name}`];
        const unreached = found.flatMap(held => held.ranges).filter(range => range.count === 0);
        return unreached.length === 0 ? [] : [`${unreached.length} blocks of ${name} never run`];
    });
}
