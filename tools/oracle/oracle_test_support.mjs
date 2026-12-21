// What the oracle's test files share: the upstream root and export that they were given, one scratch directory, the
// plants' temporary copies, and the test of a reader on cut text.
import assert from 'node:assert/strict';
import {cpSync, mkdtempSync, readFileSync, rmSync, writeFileSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {join, resolve} from 'node:path';
import {after, it} from 'node:test';
import {DEFAULT_UPSTREAM} from './upstream_checkout.mjs';

const [givenRoot, givenExport] = process.argv.slice(2);
export const ROOT = resolve(givenRoot ?? DEFAULT_UPSTREAM);
export const GIVEN_EXPORT = givenExport;

const scratch = mkdtempSync(join(tmpdir(), 'oracle-test-'));
after(() => rmSync(scratch, {recursive: true, force: true}));
export const emptyDirectory = name => mkdtempSync(join(scratch, `${name}-`));

/** A copy of `source` in a directory of its own, named for `label`, with `plant` applied to the copy. */
export function plantedCopy(source, label, plant) {
    const copy = emptyDirectory(label);
    cpSync(source, copy, {recursive: true});
    plant(copy);
    return copy;
}

/** Applies `change` to a file, and fails if the plant changed nothing. */
export function rewrite(directory, path, change) {
    const text = readFileSync(join(directory, path), 'utf8');
    const changed = change(text);
    assert.notEqual(changed, text, `the plant changed nothing in ${path}`);
    writeFileSync(join(directory, path), changed);
}

/**
 * The plants on one data set's written export: `planted` gives a copy with `plant` applied to it, `failuresOf` what
 * `prove` says of a directory, and `plantedFile` what it says after `change` to the set's file at `path`.
 */
export function plantsOn(written, dataDirectory, prove) {
    const planted = plant => plantedCopy(written(), `${dataDirectory}-plant`, plant);
    const plantedFile = (path, change) => prove(planted(directory =>
        rewrite(directory, `${dataDirectory}/${path}`, change)));
    return {planted, failuresOf: prove, plantedFile};
}

export const dropFirst = kind => text => text.replace(new RegExp(`^${kind} .*\\n`, 'm'), '');

/** The cuts that every reader of the oracle's files refuses alike, each beside what it says in refusing. */
export const ENVELOPE_CUTS = {
    'an unknown record': [text => text.replace('end\n', 'colour red\nend\n'), /expected 'end', found 'colour red'/],
    'a file without end': [text => text.replace('end\n', ''), /expected 'end', found 'the end'/],
    'a record after end': [text => `${text}end\n`, /a record after 'end'/],
};

/** A test per cut, titled by `title` and its name: `parse` refuses the cut of what `read` gives, by its message. */
export function refusesEachCut(title, cuts, read, parse) {
    for (const [what, [cut, refusal]] of Object.entries(cuts)) {
        it(`${title} ${what}`, () => {
            const text = read();
            const changed = cut(text);
            assert.notEqual(changed, text);
            assert.throws(() => parse(changed), refusal);
        });
    }
}
