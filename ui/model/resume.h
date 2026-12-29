#pragma once
#include "model.h"
#include <algorithm>
namespace archery {
// Retained RAM only. No pointers, handles or file-format dependency.
struct ResumeState {
  ToolState tool;
  Frame frames[16];
  int count, sequence, draft, revision;
  Plan plan, filter;
  int date, candidate, field, edit, id, group, arrow, selected;
  bool filtered, running;
  char nick[13];

  bool suspend(Model &m) {
    count = 0;
    if (m.stack.size()>16 || m.nick.size()>12) return false;
    running = m.t.active();
    if (!m.checkpoint()) return false;
    sequence=m.t.data().sequence;
    draft=m.t.current().id;
    revision=m.t.current().revision;
    std::copy(m.stack.begin(),m.stack.end(),frames);
    tool=m.tool;
    plan=m.plan; filter=m.filter; filtered=m.filtered;
    date=m.date; candidate=m.candidate; field=m.field; edit=m.edit;
    id=m.id; group=m.group; arrow=m.arrow; selected=m.selected;
    std::copy(m.nick.begin(),m.nick.end(),nick);
    nick[m.nick.size()]=0;
    count=int(m.stack.size());
    return true;
  }
  void restore(Model &m) {
    int n=count;
    count=0;
    if (!m.t.healthy || n<1 || n>16 || m.t.data().sequence!=sequence ||
        m.t.current().id!=draft || m.t.current().revision!=revision) return;
    m.stack.assign(frames,frames+n);
    m.tool=tool;
    m.plan=plan; m.filter=filter; m.filtered=filtered;
    m.date=date; m.candidate=candidate; m.field=field; m.edit=edit;
    m.id=id; m.group=group; m.arrow=arrow; m.selected=selected;
    m.nick=nick;
    m.restoreTraining(running);
  }
};
} // namespace archery
