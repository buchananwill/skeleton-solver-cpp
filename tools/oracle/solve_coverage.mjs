// The block coverage of the solves (single-loop proof decision 5): every block of the functions that node 7 ports must
// be seen reached by upstream running the single-loop cases, or stand on the reviewed list of `solve_unreached.mjs`.
// Nothing of upstream's conditions is restated; a block is reached because upstream was seen to run it.
import {withPreciseCoverage} from './coverage_session.mjs';
import {SOLVER_FILES, UNREACHED_BLOCKS} from './solve_unreached.mjs';
import {solveCaseId} from './solve_families.mjs';
import {recordCase} from './solve_record.mjs';
import {SOLVER_INSTANCE, straightSkeleton} from './upstream_modules.mjs';

/** How many characters of a block's own text name it on the reviewed list. */
const BLOCK_NAME_LENGTH = 40;
const ANONYMOUS = '(anonymous)';

const fileOf = url => SOLVER_FILES.find(file => url.split('?')[0].endsWith(straightSkeleton(file)));
const isSolverScript = url => url.includes(SOLVER_INSTANCE) && fileOf(url) !== undefined;

/**
 * The blocks that no case ran, outermost first: each zero-count range of each function that is not inside another, as
 * `{file, fn, block}`, where `fn` names the function it lies in and `block` begins its own text.
 */
function zeroBlocks(scripts, textOf) {
    return scripts.flatMap(script => {
        const file = fileOf(script.url);
        const text = textOf(file);
        const zero = script.functions.flatMap(({functionName, ranges}) => ranges
            .filter(({count}) => count === 0)
            .map(({startOffset, endOffset}) =>
                ({fn: functionName === '' ? ANONYMOUS : functionName, startOffset, endOffset})));
        const outermost = zero.filter(inner => !zero.some(outer => outer !== inner
            && outer.startOffset <= inner.startOffset && inner.endOffset <= outer.endOffset
            && (outer.startOffset < inner.startOffset || inner.endOffset < outer.endOffset)));
        const inOrder = outermost.toSorted((a, b) => a.startOffset - b.startOffset);
        return named(inOrder.map(({fn, startOffset, endOffset}) => ({
            file,
            fn,
            block: text.slice(startOffset, endOffset).replace(/\s+/g, ' ').trim().slice(0, BLOCK_NAME_LENGTH),
        })));
    });
}

/** The blocks with a second or later block of the same function and text numbered, so that each has its own name. */
function named(blocks) {
    const seen = new Map();
    return blocks.map(held => {
        const key = `${held.file}|${held.fn}|${held.block}`;
        const count = (seen.get(key) ?? 0) + 1;
        seen.set(key, count);
        return count === 1 ? held : {...held, block: `${held.block} #${count}`};
    });
}

/** The reviewed entry that accounts for a block, if one does. */
const accountFor = (reviewed, {file, fn, block}) =>
    reviewed.find(entry => entry.file === file && entry.fn === fn && entry.block === block);

/** The blocks of the ported functions that `items` leave unreached, solved in one instance of the solver. */
export function unreachedBlocksOf(upstream, items) {
    return withPreciseCoverage(isSolverScript, take => {
        const view = {...upstream, ...upstream.freshSolver()};
        take();
        for (const item of items) recordCase(view, item, solveCaseId);
        return zeroBlocks(take(), file => upstream.transpiledSource(straightSkeleton(file)));
    });
}

/**
 * The failures of the coverage: a block that no case ran and no reviewed entry accounts for, and a reviewed entry that
 * accounts for no unreached block, which says a case now reaches what the list excuses.
 */
export function findGaps(unreached, reviewed) {
    const unaccounted = unreached.filter(block => accountFor(reviewed, block) === undefined)
        .map(({file, fn, block}) => `${file}: ${fn}: no case reaches '${block}', and the reviewed list has no entry`);
    const stale = reviewed.filter(entry => !unreached.some(block => accountFor(reviewed, block) === entry))
        .map(({file, fn, block}) => `the reviewed list names ${file}: ${fn}: '${block}', which is reached or absent`);
    return [...unaccounted, ...stale];
}

export const findCoverageGaps = (upstream, items) => findGaps(unreachedBlocksOf(upstream, items), UNREACHED_BLOCKS);
