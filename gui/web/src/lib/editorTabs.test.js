import assert from 'node:assert/strict';
import test from 'node:test';
import { editorTabs, hasUnsavedChanges } from './editorTabs.js';

const empty = { tabs: [], activeTab: null };
const file = { id: 1, path: 'workspace/rules/A.helix', name: 'A.helix', code: 'saved A' };
const sample = { id: 2, sampleKey: 'basic', name: 'sample_basic.helix', code: 'sample A', ro: true };
const open = (state, tab) => editorTabs(state, { type: 'open', tab });
const edit = (state, code) => editorTabs(state, { type: 'edit', id: state.activeTab, code });
const active = (state) => state.tabs.find((tab) => tab.id === state.activeTab);

test('reopening files and samples selects their drafts, including empty text', () => {
  let state = edit(open(empty, file), '');
  state = edit(open(state, sample), 'edited sample');
  state = open(state, { ...file, id: 3 });
  assert.equal(active(state).code, '');
  assert.ok(hasUnsavedChanges(active(state)));
  state = open(state, { ...sample, id: 4 });
  assert.equal(state.tabs.length, 2);
  assert.equal(active(state).code, 'edited sample');
  state = editorTabs(state, { type: 'close', id: sample.id });
  assert.equal(active(state).code, '');
  state = edit(state, file.code);
  assert.equal(hasUnsavedChanges(active(state)), false);
});

test('a save completion uses the submitted text and follows its original tab', () => {
  let state = edit(open(empty, file), 'submitted');
  state = edit(state, 'typed during save');
  state = open(state, sample);
  state = editorTabs(state, { type: 'saved', id: file.id, code: 'submitted' });
  assert.equal(active(state).id, sample.id);
  state = editorTabs(state, { type: 'select', id: file.id });
  assert.equal(active(state).code, 'typed during save');
  assert.equal(active(state).savedCode, 'submitted');
  assert.ok(hasUnsavedChanges(active(state)));
});

test('renaming a dirty file keeps its buffer and its saved baseline', () => {
  const to = 'workspace/rules/B.helix';
  let state = edit(open(empty, file), 'draft');
  state = editorTabs(state, { type: 'renamed', from: file.path, to });
  state = open(state, { id: 3, path: to, code: file.code });
  assert.equal(state.tabs.length, 1);
  assert.equal(active(state).name, 'B.helix');
  assert.equal(active(state).code, 'draft');
  assert.equal(active(state).savedCode, file.code);
});

test('saving a sample as a file leaves the original sample available', () => {
  let state = edit(open(empty, sample), 'custom');
  state = editorTabs(state, { type: 'saved', id: sample.id, saveAs: true, path: file.path, code: 'custom' });
  assert.equal(hasUnsavedChanges(active(state)), false);
  state = open(state, { ...sample, id: 3 });
  assert.equal(active(state).code, sample.code);
  state = open(state, file);
  assert.equal(active(state).code, 'custom');
  assert.equal(active(state).ro, false);
});

test('textarea line ending normalization alone does not make a tab dirty', () => {
  let state = open(empty, { ...file, code: 'rule A:\r\nend\r\n' });
  state = edit(state, 'rule A:\nend\n# draft');
  assert.ok(hasUnsavedChanges(active(state)));
  state = edit(state, 'rule A:\nend\n');
  assert.equal(hasUnsavedChanges(active(state)), false);
});

test('a late file read registers the tab without taking focus', () => {
  let state = open(empty, sample);
  state = editorTabs(state, { type: 'open', activate: false, tab: file });
  assert.equal(active(state).id, sample.id);
  state = editorTabs(state, { type: 'select', id: file.id });
  assert.equal(active(state).code, file.code);
});
