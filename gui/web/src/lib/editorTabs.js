export function hasUnsavedChanges(tab) {
  return tab.code !== tab.savedCode;
}

export function editorTabs(state, action) {
  const { tabs, activeTab } = state;
  switch (action.type) {
    case 'open': {
      const tab = action.tab;
      const existing = tabs.find((t) => tab.path ? t.path === tab.path : t.sampleKey === tab.sampleKey);
      if (existing) return { tabs, activeTab: existing.id };
      return { tabs: [...tabs, { ...tab, savedCode: tab.code }], activeTab: tab.id };
    }
    case 'select':
      return { tabs, activeTab: action.id };
    case 'edit':
      return { ...state, tabs: tabs.map((t) => t.id === action.id ? { ...t, code: action.code } : t) };
    case 'close': {
      const remaining = tabs.filter((t) => t.id !== action.id);
      const nextActive = activeTab === action.id ? remaining.at(-1)?.id ?? null : activeTab;
      return { tabs: remaining, activeTab: nextActive };
    }
    case 'saved':
      const updated = tabs.map((t) => {
        if (t.id !== action.id) return t;
        const saved = { ...t, savedCode: action.code };
        if (!action.saveAs) return saved;
        return { ...saved, path: action.path, name: action.path.split('/').pop(), ro: false, sampleKey: null };
      });
      return { ...state, tabs: updated };
    case 'renamed':
      return { ...state, tabs: tabs.map((t) => t.path === action.from
        ? { ...t, path: action.to, name: action.to.split('/').pop() }
        : t) };
    default:
      return state;
  }
}
