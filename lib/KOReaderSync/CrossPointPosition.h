#pragma once

#include <cstdint>

/**
 * CrossPoint position representation.
 */
struct CrossPointPosition {
  int spineIndex;                  // Current spine item (chapter) index
  int pageNumber;                  // Current page within the spine item
  int totalPages;                  // Total pages in the current spine item
  uint32_t visibleTextOffset = 0;  // Authoritative zero-based visible codepoint offset
  bool hasVisibleTextOffset = false;
  uint16_t paragraphIndex = 0;         // 1-based synthetic paragraph index from XPath p[N]
  bool hasParagraphIndex = false;      // True when paragraphIndex was resolved from XPath
  uint16_t liIndex = 0;                // Running <li> count at the matched XPath element
  bool hasLiIndex = false;             // True when target element is <li> and liIndex was resolved
  char xpathAnchorId[64] = {};         // First <a id> captured inside the matched XPath element
  bool hasResolvedSpineIndex = false;  // Spine came from local state or a content anchor, not percentage
  bool hasMappedPage = false;          // Page came from local layout data, not percentage scaling
};

struct LocalSyncPosition {
  enum class Source : uint8_t { Reader, Footnote, UnresolvedFootnote };

  CrossPointPosition position;
  Source source = Source::Reader;

  static LocalSyncPosition fromFootnote(const CrossPointPosition& anchor, int spineCount) {
    const bool valid = anchor.spineIndex >= 0 && anchor.spineIndex < spineCount && anchor.pageNumber >= 0 &&
                       anchor.pageNumber < anchor.totalPages;
    return {anchor, valid ? Source::Footnote : Source::UnresolvedFootnote};
  }

  bool canUpload() const { return source != Source::UnresolvedFootnote; }
  bool canApplyRemoteAutomatically() const { return source == Source::Reader; }
};
