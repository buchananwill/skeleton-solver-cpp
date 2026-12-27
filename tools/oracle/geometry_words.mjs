// The words of the geometry data's grammar that more than one of its modules names (geometry proof section 1's
// format).

/**
 * Each policy of a strips query, by the name its record holds: the words that spell it, and what follows them where it
 * takes an argument, `whole` being a count and `number` a double.
 */
export const STRIP_POLICIES = {
    plain: {words: ['plain']},
    merge_group: {words: ['merge_group'], argument: 'whole'},
    min_edge_length: {words: ['min_edge_length'], argument: 'number'},
};

/** The refusal kinds that upstream's throws give (geometry 8). The library has two further kinds, of its own. */
export const REFUSAL = {
    incompleteResult: 'incomplete_result',
    invalidOffset: 'invalid_offset',
    invalidMinEdgeLength: 'invalid_min_edge_length',
    untraceableFace: 'untraceable_face',
};
export const REFUSAL_KINDS = Object.values(REFUSAL);

/** Why a projection's chain did not close (`unclosed_chain_reason`), as the data spells it. */
export const CHAIN_REASONS = ['no_successor', 'rejoined_mid_chain'];

/** How a query is written: its answer in full, or the digest of what the full answer would be. */
export const FORMS = ['values', 'digest'];
