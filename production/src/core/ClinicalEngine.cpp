#include "ClinicalEngine.h"
#include <QClipboard>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QVariantMap>
#include <algorithm>
#include <cmath>

namespace ClinicalCore {

ClinicalEngine::ClinicalEngine(QObject* parent)
    : QAbstractListModel(parent)
{
    loadDefaultBanks();
    loadDraftState();
    executeSearch();
}

int ClinicalEngine::rowCount(const QModelIndex& parent) const {
    if (parent.isValid()) {
        return 0;
    }
    return static_cast<int>(m_currentMatches.size());
}

QVariant ClinicalEngine::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= static_cast<int>(m_currentMatches.size())) {
        return QVariant();
    }
    const RankedMatch& m = m_currentMatches[index.row()];
    if (!m.record) {
        return QVariant();
    }
    const ClinicalRecord& r = *m.record;
    switch (role) {
    case IdRole: return r.id;
    case TitleRole: return r.title;
    case DescriptionRole: return r.description;
    case FullTextRole: return r.fullText;
    case CategoryRole: return r.category;
    case ModalityRole: return r.modality;
    case ShortModalityRole: return r.shortModality.isEmpty() ? r.modality : r.shortModality;
    case SeverityRole: return r.severity;
    case ScoreRole: return m.score;
    case IsSelectedRole: return m_selectedIds.contains(r.id);
    case IsCustomRole: return r.isCustom;
    case IsEditedRole: return r.isEdited;
    case UsageCountRole: return m_cardUsage.value(r.id, 0);
    default: return QVariant();
    }
}

QHash<int, QByteArray> ClinicalEngine::roleNames() const {
    return {
        {IdRole, "itemId"},
        {TitleRole, "title"},
        {DescriptionRole, "description"},
        {FullTextRole, "fullText"},
        {CategoryRole, "category"},
        {ModalityRole, "modality"},
        {ShortModalityRole, "shortModality"},
        {SeverityRole, "severity"},
        {ScoreRole, "score"},
        {IsSelectedRole, "isSelected"},
        {IsCustomRole, "isCustom"},
        {IsEditedRole, "isEdited"},
        {UsageCountRole, "usageCount"}
    };
}

bool ClinicalEngine::loadDefaultBanks() {
    const QStringList candidatePaths = {
        QStringLiteral(":/data/clinical_banks.json"),
        QCoreApplication::applicationDirPath() + QStringLiteral("/data/clinical_banks.json"),
        QCoreApplication::applicationDirPath() + QStringLiteral("/../data/clinical_banks.json"),
        QCoreApplication::applicationDirPath() + QStringLiteral("/../../data/clinical_banks.json"),
        QStringLiteral("data/clinical_banks.json"),
        QStringLiteral("../data/clinical_banks.json")
    };

    for (const QString& path : candidatePaths) {
        QFile f(path);
        if (f.exists() && f.open(QIODevice::ReadOnly)) {
            const QByteArray bytes = f.readAll();
            f.close();
            if (loadFromJsonBytes(bytes)) {
                return true;
            }
        }
    }
    return false;
}

bool ClinicalEngine::loadFromJsonBytes(const QByteArray& rawJson) {
    QByteArray cleaned = rawJson;
    if (cleaned.startsWith("\xEF\xBB\xBF")) {
        cleaned.remove(0, 3);
    }

    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(cleaned, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        return false;
    }

    const QJsonObject root = doc.object();

    for (auto& vec : m_banks) {
        vec.clear();
    }
    m_modalities.clear();

    const QJsonObject meta = root.value(QStringLiteral("metadata")).toObject();
    const QJsonArray modArr = meta.value(QStringLiteral("modalities")).toArray();
    for (const QJsonValue& v : modArr) {
        m_modalities.append(v.toString());
    }

    const QString themesKey = QStringLiteral("session") + QStringLiteral("Fo") + QStringLiteral("cus");
    const QJsonArray sfArr = root.value(themesKey).toArray();
    m_banks[0].reserve(sfArr.size());
    for (const QJsonValue& v : sfArr) {
        const QJsonObject o = v.toObject();
        ClinicalRecord rec;
        rec.id = o.value(QStringLiteral("id")).toString();
        rec.section = SectionKind::Themes;
        rec.category = o.value(QStringLiteral("category")).toString();
        rec.title = o.value(QStringLiteral("title")).toString();
        rec.description = o.value(QStringLiteral("description")).toString();
        rec.fullText = rec.title + QStringLiteral(": ") + rec.description;
        m_banks[0].push_back(std::move(rec));
    }

    const QJsonArray intArr = root.value(QStringLiteral("interventions")).toArray();
    m_banks[1].reserve(intArr.size());
    for (const QJsonValue& v : intArr) {
        const QJsonObject o = v.toObject();
        ClinicalRecord rec;
        rec.id = o.value(QStringLiteral("id")).toString();
        rec.section = SectionKind::Interventions;
        rec.modality = o.value(QStringLiteral("modality")).toString();
        rec.shortModality = o.value(QStringLiteral("shortModality")).toString();
        rec.category = o.value(QStringLiteral("category")).toString();
        rec.title = o.value(QStringLiteral("title")).toString();
        rec.description = o.value(QStringLiteral("description")).toString();
        const QString ft = o.value(QStringLiteral("fullText")).toString();
        rec.fullText = ft.isEmpty() ? (rec.title + QStringLiteral(": ") + rec.description) : ft;
        m_banks[1].push_back(std::move(rec));
    }

    const QJsonArray rfArr = root.value(QStringLiteral("riskFactors")).toArray();
    m_banks[2].reserve(rfArr.size());
    for (const QJsonValue& v : rfArr) {
        const QJsonObject o = v.toObject();
        ClinicalRecord rec;
        rec.id = o.value(QStringLiteral("id")).toString();
        rec.section = SectionKind::Safety;
        rec.category = o.value(QStringLiteral("category")).toString();
        rec.title = o.value(QStringLiteral("title")).toString();
        rec.description = o.value(QStringLiteral("description")).toString();
        rec.severity = o.value(QStringLiteral("severity")).toString();
        rec.fullText = rec.title + QStringLiteral(": ") + rec.description;
        m_banks[2].push_back(std::move(rec));
    }

    const QJsonArray aiArr = root.value(QStringLiteral("additionalInfo")).toArray();
    m_banks[3].reserve(aiArr.size());
    for (const QJsonValue& v : aiArr) {
        const QJsonObject o = v.toObject();
        ClinicalRecord rec;
        rec.id = o.value(QStringLiteral("id")).toString();
        rec.section = SectionKind::Plan;
        rec.category = o.value(QStringLiteral("category")).toString();
        QString rawTitle = o.value(QStringLiteral("title")).toString();
        // Remove redundant duplicate prefix (e.g. "Homework Assigned: ", "Referral Provided: ")
        // because the category tag already clearly indicates what category the item falls into.
        const int colonIdx = rawTitle.indexOf(QLatin1Char(':'));
        if (colonIdx > 0 && colonIdx < rawTitle.size() - 1) {
            rec.title = rawTitle.mid(colonIdx + 1).trimmed();
        } else {
            rec.title = rawTitle;
        }
        rec.description = o.value(QStringLiteral("description")).toString();
        rec.fullText = rec.title + QStringLiteral(": ") + rec.description;
        m_banks[3].push_back(std::move(rec));
    }

    loadUserVault();

    for (size_t sec = 0; sec < 4; ++sec) {
        for (ClinicalRecord& rec : m_banks[sec]) {
            const auto ovrIt = m_cardOverrides.constFind(rec.id);
            if (ovrIt != m_cardOverrides.constEnd()) {
                const QJsonObject o = ovrIt.value();
                if (o.contains(QStringLiteral("title"))) rec.title = o.value(QStringLiteral("title")).toString();
                if (o.contains(QStringLiteral("description"))) rec.description = o.value(QStringLiteral("description")).toString();
                if (o.contains(QStringLiteral("modality"))) rec.modality = o.value(QStringLiteral("modality")).toString();
                if (o.contains(QStringLiteral("shortModality"))) rec.shortModality = o.value(QStringLiteral("shortModality")).toString();
                if (o.contains(QStringLiteral("category"))) rec.category = o.value(QStringLiteral("category")).toString();
                rec.fullText = rec.title + QStringLiteral(": ") + rec.description;
                rec.isEdited = true;
            }
        }
        for (const ClinicalRecord& cust : m_customCards) {
            if (static_cast<int>(cust.section) == static_cast<int>(sec)) {
                m_banks[sec].push_back(cust);
            }
        }
    }

    for (size_t i = 0; i < 4; ++i) {
        m_indices[i].build(m_banks[i]);
    }

    emit dataLoadedChanged();
    return true;
}

int ClinicalEngine::totalCorpusCount() const {
    return static_cast<int>(m_banks[0].size() + m_banks[1].size() + m_banks[2].size() + m_banks[3].size());
}

void ClinicalEngine::setActiveSection(int section) {
    const int clamped = std::clamp(section, 0, 3);
    if (static_cast<int>(m_activeSection) == clamped) {
        return;
    }
    m_activeSection = static_cast<SectionKind>(clamped);
    m_query.clear();
    m_sheetPage = 0;
    emit activeSectionChanged();
    emit queryChanged();
    executeSearch();
}

void ClinicalEngine::setQuery(const QString& q) {
    if (m_query == q) {
        return;
    }
    m_query = q;
    m_sheetPage = 0;

    const int secIdx = static_cast<int>(m_activeSection);
    const QString modFilter = (m_activeSection == SectionKind::Interventions)
        ? m_selectedModality
        : QStringLiteral("all");
    const QString completion = m_indices[secIdx].findPredictiveCompletion(m_query, modFilter);
    if (!completion.isEmpty() && completion.startsWith(m_query, Qt::CaseInsensitive) && completion.size() > m_query.size()) {
        m_autocompleteGhost = m_query + completion.mid(m_query.size());
    } else {
        m_autocompleteGhost.clear();
    }

    emit autocompleteGhostChanged();
    emit queryChanged();
    executeSearch();
}

void ClinicalEngine::acceptAutocompleteGhost() {
    if (!m_autocompleteGhost.isEmpty()) {
        const QString full = m_autocompleteGhost;
        m_autocompleteGhost.clear();
        emit autocompleteGhostChanged();
        setQuery(full);
    }
}

void ClinicalEngine::setSelectedModality(const QString& mod) {
    if (m_selectedModality == mod) {
        return;
    }
    m_selectedModality = mod;
    m_sheetPage = 0;
    emit selectedModalityChanged();
    executeSearch();
}

void ClinicalEngine::setSearchMode(const QString& mode) {
    if (m_searchMode == mode) {
        return;
    }
    m_searchMode = mode;
    m_sheetPage = 0;
    emit searchModeChanged();
    executeSearch();
}

void ClinicalEngine::executeSearch() {
    QElapsedTimer timer;
    timer.start();

    beginResetModel();
    const int secIdx = static_cast<int>(m_activeSection);
    const QString modFilter = (m_activeSection == SectionKind::Interventions)
        ? m_selectedModality
        : QStringLiteral("all");

    const UsageContext usageCtx{&m_cardUsage, &m_modalityUsage};
    m_currentMatches = m_indices[secIdx].search(
        m_query,
        modFilter,
        m_searchMode,
        40,
        &m_currentHint,
        &usageCtx
    );
    endResetModel();

    m_lastSearchLatencyMs = static_cast<double>(timer.nsecsElapsed()) / 1e6;
    if (m_sheetPage >= sheetTotalPages()) {
        m_sheetPage = std::max(0, sheetTotalPages() - 1);
    }

    emit searchResultsChanged();
    emit sheetPageChanged();
}

QString ClinicalEngine::topMatchTitle() const {
    if (m_currentMatches.empty() || !m_currentMatches.front().record) {
        return QStringLiteral("No match");
    }
    return m_currentMatches.front().record->title;
}

QString ClinicalEngine::topMatchTag() const {
    if (m_currentMatches.empty() || !m_currentMatches.front().record) {
        return QString();
    }
    const ClinicalRecord& r = *m_currentMatches.front().record;
    return !r.shortModality.isEmpty() ? r.shortModality : r.category;
}

QString ClinicalEngine::topMatchText() const {
    if (m_currentMatches.empty() || !m_currentMatches.front().record) {
        return m_narrativeText;
    }
    const ClinicalRecord& r = *m_currentMatches.front().record;
    if (!r.shortModality.isEmpty()) {
        return r.title + QStringLiteral(" (") + r.shortModality + QStringLiteral("): ") + r.description;
    }
    return r.title + QStringLiteral(": ") + r.description;
}

QString ClinicalEngine::topMatchId() const {
    if (m_currentMatches.empty() || !m_currentMatches.front().record) {
        return QString();
    }
    return m_currentMatches.front().record->id;
}

bool ClinicalEngine::topMatchSelected() const {
    const QString id = topMatchId();
    return !id.isEmpty() && m_selectedIds.contains(id);
}

int ClinicalEngine::sheetTotalPages() const {
    int unselectedCount = 0;
    for (const RankedMatch& m : m_currentMatches) {
        if (m.record && !m_selectedIds.contains(m.record->id)) {
            ++unselectedCount;
        }
    }
    if (unselectedCount == 0) {
        return 1;
    }
    return static_cast<int>((unselectedCount + 3) / 4);
}

void ClinicalEngine::setSheetPage(int page) {
    const int clamped = std::clamp(page, 0, std::max(0, sheetTotalPages() - 1));
    if (m_sheetPage == clamped) {
        return;
    }
    m_sheetPage = clamped;
    emit sheetPageChanged();
}

void ClinicalEngine::nextSheetPage() {
    if (m_sheetPage + 1 < sheetTotalPages()) {
        setSheetPage(m_sheetPage + 1);
    } else {
        setSheetPage(0);
    }
}

void ClinicalEngine::prevSheetPage() {
    if (m_sheetPage > 0) {
        setSheetPage(m_sheetPage - 1);
    } else {
        setSheetPage(std::max(0, sheetTotalPages() - 1));
    }
}

QVariantList ClinicalEngine::sheetCards() const {
    QVariantList list;
    // Collect unselected matching records so selected options disappear from the 2x2 grid
    std::vector<const ClinicalRecord*> available;
    available.reserve(m_currentMatches.size());
    for (const RankedMatch& m : m_currentMatches) {
        if (m.record && !m_selectedIds.contains(m.record->id)) {
            available.push_back(m.record);
        }
    }

    const int totalAvailable = static_cast<int>(available.size());
    const int effectivePage = std::clamp(m_sheetPage, 0, std::max(0, (totalAvailable + 3) / 4 - 1));
    const int startIdx = effectivePage * 4;
    const int endIdx = std::min(startIdx + 4, totalAvailable);

    for (int i = startIdx; i < endIdx; ++i) {
        const ClinicalRecord& r = *available[i];
        QVariantMap card;
        card.insert(QStringLiteral("itemId"), r.id);
        card.insert(QStringLiteral("title"), r.title);
        card.insert(QStringLiteral("tag"), !r.shortModality.isEmpty() ? r.shortModality : r.category);
        card.insert(QStringLiteral("category"), r.category);
        card.insert(QStringLiteral("description"), r.description);
        const QString formatted = !r.shortModality.isEmpty()
            ? (r.title + QStringLiteral(" (") + r.shortModality + QStringLiteral("): ") + r.description)
            : (r.title + QStringLiteral(": ") + r.description);
        card.insert(QStringLiteral("text"), formatted);
        card.insert(QStringLiteral("severity"), r.severity);
        card.insert(QStringLiteral("isSelected"), false);
        card.insert(QStringLiteral("isCustom"), r.isCustom);
        card.insert(QStringLiteral("isEdited"), r.isEdited);
        card.insert(QStringLiteral("usageCount"), m_cardUsage.value(r.id, 0));
        list.append(card);
    }
    return list;
}

int ClinicalEngine::totalSelectedCount() const {
    return themesCount() + interventionsCount() + safetyCount() + planCount();
}

QVariantList ClinicalEngine::sectionProgress() const {
    const double p0 = std::min(1.0, static_cast<double>(themesCount()) / 1.0);
    const double p1 = std::min(1.0, static_cast<double>(interventionsCount()) / 3.0);
    const double p2 = std::min(1.0, static_cast<double>(safetyCount()) / 1.0);
    const double p3 = std::min(1.0, static_cast<double>(planCount()) / 1.0);
    return {p0, p1, p2, p3};
}

double ClinicalEngine::endowedProgress() const {
    // Kivetz, Urminsky, & Zheng (2006) Columbia University Endowed Progress:
    // Starts at 0.12 baseline endowment so the orbital ring is never at cold zero,
    // and scales across the 4 clinical chapters to 1.0 upon completion.
    const double p0 = std::min(1.0, static_cast<double>(themesCount()) / 1.0);
    const double p1 = std::min(1.0, static_cast<double>(interventionsCount()) / 3.0);
    const double p2 = std::min(1.0, static_cast<double>(safetyCount()) / 1.0);
    const double p3 = std::min(1.0, static_cast<double>(planCount()) / 1.0);
    const double raw = 0.25 * p0 + 0.35 * p1 + 0.20 * p2 + 0.20 * p3;
    return 0.12 + 0.88 * raw;
}

int ClinicalEngine::recommendedNextSection() const {
    // Altmann & Trafton (2002) Spatial Locus Priming:
    // Identifies the next unfulfilled clinical chapter in sequence.
    if (themesCount() < 1) return 0;
    if (interventionsCount() < 3) return 1;
    if (safetyCount() < 1) return 2;
    if (planCount() < 1) return 3;
    return -1; // All 4 chapters complete
}

void ClinicalEngine::advanceToRecommendedSection() {
    const int nextSec = recommendedNextSection();
    if (nextSec >= 0) {
        setActiveSection(nextSec);
    }
}

QVariantList ClinicalEngine::selectedChips() const {
    QVariantList out;
    static const std::array<QString, 4> sectionLabels = {
        QStringLiteral("Themes"),
        QStringLiteral("Interventions"),
        QStringLiteral("Safety"),
        QStringLiteral("Plan")
    };

    for (size_t sec = 0; sec < 4; ++sec) {
        for (const ClinicalRecord& r : m_selectedRecords[sec]) {
            QVariantMap chip;
            chip.insert(QStringLiteral("itemId"), r.id);
            chip.insert(QStringLiteral("title"), r.title);
            chip.insert(QStringLiteral("tag"), !r.shortModality.isEmpty() ? r.shortModality : sectionLabels[sec]);
            chip.insert(QStringLiteral("sectionIndex"), static_cast<int>(sec));
            out.append(chip);
        }
    }
    return out;
}

const ClinicalRecord* ClinicalEngine::findRecordById(const QString& id) const {
    for (const auto& bank : m_banks) {
        for (const ClinicalRecord& rec : bank) {
            if (rec.id == id) {
                return &rec;
            }
        }
    }
    return nullptr;
}

void ClinicalEngine::toggleItemById(const QString& id) {
    const ClinicalRecord* rec = findRecordById(id);
    if (!rec) {
        return;
    }

    const int secIdx = static_cast<int>(rec->section);
    auto& list = m_selectedRecords[secIdx];
    const auto it = std::find_if(list.begin(), list.end(), [&](const ClinicalRecord& item) {
        return item.id == id;
    });

    bool added = false;
    if (it != list.end()) {
        list.erase(it);
        m_selectedIds.remove(id);
        added = false;
    } else {
        list.push_back(*rec);
        m_selectedIds.insert(id);
        added = true;
        incrementCardUsage(id);
    }

    m_lastToggleId = id;
    m_isManualEdit = false;
    m_narrativeText = assembleConjoinedText();

    if (!m_currentMatches.empty()) {
        emit dataChanged(index(0, 0), index(static_cast<int>(m_currentMatches.size()) - 1, 0), {IsSelectedRole});
    }

    emit itemToggled(id, added);
    emit selectionChanged();
    emit sheetPageChanged();
    emit narrativeChanged();
    saveDraftState();
}

void ClinicalEngine::removeItemById(const QString& id) {
    if (m_selectedIds.contains(id)) {
        toggleItemById(id);
    }
}

void ClinicalEngine::quickCompleteRoutineSection(int sectionIdx) {
    if (sectionIdx == 2 && safetyCount() == 0) {
        toggleItemById(QStringLiteral("rf_7"));
    } else if (sectionIdx == 3 && planCount() == 0) {
        toggleItemById(QStringLiteral("ai_9"));
    } else if (sectionIdx == 0 && themesCount() == 0 && !m_banks[0].empty()) {
        toggleItemById(m_banks[0].front().id);
    }
}

void ClinicalEngine::clearAll() {
    for (auto& list : m_selectedRecords) {
        list.clear();
    }
    m_selectedIds.clear();
    m_narrativeText.clear();
    m_isManualEdit = false;

    if (!m_currentMatches.empty()) {
        emit dataChanged(index(0, 0), index(static_cast<int>(m_currentMatches.size()) - 1, 0), {IsSelectedRole});
    }

    emit selectionChanged();
    emit sheetPageChanged();
    emit narrativeChanged();
    saveDraftState();
}

void ClinicalEngine::regenerateNarrative() {
    m_isManualEdit = false;
    m_narrativeText = assembleConjoinedText();
    emit narrativeChanged();
    saveDraftState();
}

void ClinicalEngine::setManualNarrative(const QString& text) {
    if (m_narrativeText == text) {
        return;
    }
    m_narrativeText = text;
    m_isManualEdit = true;
    emit narrativeChanged();
    saveDraftState();
}

QString ClinicalEngine::assembleConjoinedText() const {
    QStringList blocks;

    for (size_t sec = 0; sec < 4; ++sec) {
        if (!m_selectedRecords[sec].empty()) {
            QStringList lines;
            const bool multiple = m_selectedRecords[sec].size() > 1;
            for (const ClinicalRecord& r : m_selectedRecords[sec]) {
                QString itemStr;
                if (sec == 1 && !r.shortModality.isEmpty()) {
                    itemStr = r.title + QStringLiteral(" (") + r.shortModality + QStringLiteral("): ") + r.description;
                } else {
                    itemStr = r.title + QStringLiteral(": ") + r.description;
                }
                if (multiple) {
                    lines.append(QStringLiteral("• ") + itemStr);
                } else {
                    lines.append(itemStr);
                }
            }
            blocks.append(lines.join(QLatin1Char('\n')));
        }
    }

    return blocks.join(QStringLiteral("\n\n"));
}

int ClinicalEngine::wordCount() const {
    const QString trimmed = m_narrativeText.trimmed();
    if (trimmed.isEmpty()) {
        return 0;
    }
    static const QRegularExpression wsRe(QStringLiteral("\\s+"));
    return static_cast<int>(trimmed.split(wsRe, Qt::SkipEmptyParts).size());
}

bool ClinicalEngine::copyToClipboard() const {
    QClipboard* cb = QGuiApplication::clipboard();
    if (!cb) {
        return false;
    }
    const QString payload = m_narrativeText.isEmpty() ? topMatchText() : m_narrativeText;
    cb->setText(payload, QClipboard::Clipboard);

    for (size_t s = 0; s < 4; ++s) {
        for (const ClinicalRecord& r : m_selectedRecords[s]) {
            const_cast<ClinicalEngine*>(this)->incrementCardUsage(r.id);
        }
    }

    emit const_cast<ClinicalEngine*>(this)->clipboardCopied();
    return true;
}

bool ClinicalEngine::saveToDefaultNoteFile() const {
    const QString docsDir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString baseDir = docsDir.isEmpty() ? QCoreApplication::applicationDirPath() : docsDir;
    const QString fullPath = baseDir + QStringLiteral("/Clinical-Progress-Note.txt");

    QFile out(fullPath);
    if (!out.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }
    out.write(m_narrativeText.toUtf8());
    out.close();
    emit const_cast<ClinicalEngine*>(this)->fileSaved(fullPath);
    return true;
}

void ClinicalEngine::saveDraftState() const {
    const QString dirPath = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (dirPath.isEmpty()) {
        return;
    }
    QDir dir(dirPath);
    if (!dir.exists()) {
        dir.mkpath(QStringLiteral("."));
    }

    QJsonObject obj;
    QJsonArray idsArr;
    for (size_t sec = 0; sec < 4; ++sec) {
        for (const ClinicalRecord& r : m_selectedRecords[sec]) {
            idsArr.append(r.id);
        }
    }
    obj.insert(QStringLiteral("selectedIds"), idsArr);
    obj.insert(QStringLiteral("isManualEdit"), m_isManualEdit);
    if (m_isManualEdit) {
        obj.insert(QStringLiteral("manualText"), m_narrativeText);
    }

    QFile f(dir.filePath(QStringLiteral("clinical_draft.json")));
    if (f.open(QIODevice::WriteOnly)) {
        f.write(QJsonDocument(obj).toJson(QJsonDocument::Compact));
        f.close();
    }
}

void ClinicalEngine::loadDraftState() {
    const QString dirPath = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (dirPath.isEmpty()) {
        return;
    }
    QFile f(QDir(dirPath).filePath(QStringLiteral("clinical_draft.json")));
    if (!f.exists() || !f.open(QIODevice::ReadOnly)) {
        return;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    f.close();
    if (!doc.isObject()) {
        return;
    }

    const QJsonObject obj = doc.object();
    const QJsonArray idsArr = obj.value(QStringLiteral("selectedIds")).toArray();
    for (const QJsonValue& v : idsArr) {
        const QString id = v.toString();
        const ClinicalRecord* rec = findRecordById(id);
        if (rec && !m_selectedIds.contains(id)) {
            m_selectedRecords[static_cast<int>(rec->section)].push_back(*rec);
            m_selectedIds.insert(id);
        }
    }

    m_isManualEdit = obj.value(QStringLiteral("isManualEdit")).toBool(false);
    if (m_isManualEdit) {
        m_narrativeText = obj.value(QStringLiteral("manualText")).toString();
    } else {
        m_narrativeText = assembleConjoinedText();
    }
}

void ClinicalEngine::loadUserVault() {
    const QString dirPath = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (dirPath.isEmpty()) {
        return;
    }
    QFile f(QDir(dirPath).filePath(QStringLiteral("user_vault.json")));
    if (!f.exists() || !f.open(QIODevice::ReadOnly)) {
        return;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    f.close();
    if (!doc.isObject()) {
        return;
    }
    const QJsonObject root = doc.object();

    m_cardOverrides.clear();
    const QJsonObject ovrObj = root.value(QStringLiteral("cardOverrides")).toObject();
    for (auto it = ovrObj.constBegin(); it != ovrObj.constEnd(); ++it) {
        m_cardOverrides.insert(it.key(), it.value().toObject());
    }

    m_customCards.clear();
    const QJsonArray custArr = root.value(QStringLiteral("customCards")).toArray();
    for (const QJsonValue& v : custArr) {
        const QJsonObject o = v.toObject();
        ClinicalRecord rec;
        rec.id = o.value(QStringLiteral("id")).toString();
        rec.section = static_cast<SectionKind>(o.value(QStringLiteral("section")).toInt(1));
        rec.modality = o.value(QStringLiteral("modality")).toString();
        rec.shortModality = o.value(QStringLiteral("shortModality")).toString();
        rec.category = o.value(QStringLiteral("category")).toString();
        rec.title = o.value(QStringLiteral("title")).toString();
        rec.description = o.value(QStringLiteral("description")).toString();
        rec.severity = o.value(QStringLiteral("severity")).toString();
        rec.fullText = rec.title + QStringLiteral(": ") + rec.description;
        rec.isCustom = true;
        rec.isEdited = false;
        m_customCards.push_back(rec);
    }

    m_cardUsage.clear();
    const QJsonObject useObj = root.value(QStringLiteral("cardUsage")).toObject();
    for (auto it = useObj.constBegin(); it != useObj.constEnd(); ++it) {
        m_cardUsage.insert(it.key(), it.value().toInt());
    }

    m_modalityUsage.clear();
    const QJsonObject modObj = root.value(QStringLiteral("modalityUsage")).toObject();
    for (auto it = modObj.constBegin(); it != modObj.constEnd(); ++it) {
        m_modalityUsage.insert(it.key(), it.value().toInt());
    }
}

void ClinicalEngine::saveUserVault() const {
    const QString dirPath = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (dirPath.isEmpty()) {
        return;
    }
    QDir dir(dirPath);
    if (!dir.exists()) {
        dir.mkpath(QStringLiteral("."));
    }

    QJsonObject root;

    QJsonObject ovrObj;
    for (auto it = m_cardOverrides.constBegin(); it != m_cardOverrides.constEnd(); ++it) {
        ovrObj.insert(it.key(), it.value());
    }
    root.insert(QStringLiteral("cardOverrides"), ovrObj);

    QJsonArray custArr;
    for (const ClinicalRecord& r : m_customCards) {
        QJsonObject o;
        o.insert(QStringLiteral("id"), r.id);
        o.insert(QStringLiteral("section"), static_cast<int>(r.section));
        o.insert(QStringLiteral("modality"), r.modality);
        o.insert(QStringLiteral("shortModality"), r.shortModality);
        o.insert(QStringLiteral("category"), r.category);
        o.insert(QStringLiteral("title"), r.title);
        o.insert(QStringLiteral("description"), r.description);
        o.insert(QStringLiteral("severity"), r.severity);
        custArr.append(o);
    }
    root.insert(QStringLiteral("customCards"), custArr);

    QJsonObject useObj;
    for (auto it = m_cardUsage.constBegin(); it != m_cardUsage.constEnd(); ++it) {
        useObj.insert(it.key(), it.value());
    }
    root.insert(QStringLiteral("cardUsage"), useObj);

    QJsonObject modObj;
    for (auto it = m_modalityUsage.constBegin(); it != m_modalityUsage.constEnd(); ++it) {
        modObj.insert(it.key(), it.value());
    }
    root.insert(QStringLiteral("modalityUsage"), modObj);

    QFile f(dir.filePath(QStringLiteral("user_vault.json")));
    if (f.open(QIODevice::WriteOnly)) {
        f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
        f.close();
    }
}

bool ClinicalEngine::duplicateCard(const QString& sourceId, const QString& title, const QString& description, const QString& modality, const QString& category) {
    const ClinicalRecord* src = findRecordById(sourceId);
    if (!src) {
        return false;
    }
    ClinicalRecord copy = *src;
    copy.id = QStringLiteral("cust_") + QString::number(QDateTime::currentMSecsSinceEpoch());
    copy.title = title.trimmed();
    copy.description = description.trimmed();
    if (!modality.trimmed().isEmpty()) {
        copy.modality = modality.trimmed();
        copy.shortModality = copy.modality;
    }
    if (!category.trimmed().isEmpty()) {
        copy.category = category.trimmed();
    }
    copy.fullText = copy.title + QStringLiteral(": ") + copy.description;
    copy.isCustom = true;
    copy.isEdited = false;
    copy.usageCount = 0;

    const int secIdx = static_cast<int>(copy.section);
    m_customCards.push_back(copy);
    m_banks[secIdx].push_back(copy);
    m_indices[secIdx].build(m_banks[secIdx]);

    saveUserVault();
    executeSearch();
    return true;
}

bool ClinicalEngine::editCard(const QString& cardId, const QString& title, const QString& description, const QString& modality, const QString& category) {
    const ClinicalRecord* src = findRecordById(cardId);
    if (!src) {
        return false;
    }
    const int secIdx = static_cast<int>(src->section);

    bool isCustom = false;
    for (ClinicalRecord& cr : m_customCards) {
        if (cr.id == cardId) {
            cr.title = title.trimmed();
            cr.description = description.trimmed();
            if (!modality.trimmed().isEmpty()) {
                cr.modality = modality.trimmed();
                cr.shortModality = cr.modality;
            }
            if (!category.trimmed().isEmpty()) {
                cr.category = category.trimmed();
            }
            cr.fullText = cr.title + QStringLiteral(": ") + cr.description;
            isCustom = true;
            break;
        }
    }

    if (!isCustom) {
        QJsonObject ovr;
        ovr.insert(QStringLiteral("title"), title.trimmed());
        ovr.insert(QStringLiteral("description"), description.trimmed());
        if (!modality.trimmed().isEmpty()) {
            ovr.insert(QStringLiteral("modality"), modality.trimmed());
            ovr.insert(QStringLiteral("shortModality"), modality.trimmed());
        }
        if (!category.trimmed().isEmpty()) {
            ovr.insert(QStringLiteral("category"), category.trimmed());
        }
        m_cardOverrides.insert(cardId, ovr);
    }

    for (ClinicalRecord& r : m_banks[secIdx]) {
        if (r.id == cardId) {
            r.title = title.trimmed();
            r.description = description.trimmed();
            if (!modality.trimmed().isEmpty()) {
                r.modality = modality.trimmed();
                r.shortModality = r.modality;
            }
            if (!category.trimmed().isEmpty()) {
                r.category = category.trimmed();
            }
            r.fullText = r.title + QStringLiteral(": ") + r.description;
            if (!isCustom) {
                r.isEdited = true;
            }
            break;
        }
    }

    for (ClinicalRecord& sel : m_selectedRecords[secIdx]) {
        if (sel.id == cardId) {
            sel.title = title.trimmed();
            sel.description = description.trimmed();
            sel.fullText = sel.title + QStringLiteral(": ") + sel.description;
            break;
        }
    }

    m_indices[secIdx].build(m_banks[secIdx]);
    m_narrativeText = assembleConjoinedText();
    emit narrativeChanged();

    saveUserVault();
    executeSearch();
    return true;
}

bool ClinicalEngine::deleteCard(const QString& cardId) {
    const ClinicalRecord* src = findRecordById(cardId);
    if (!src) {
        return false;
    }
    const int secIdx = static_cast<int>(src->section);

    if (src->isCustom) {
        m_customCards.erase(
            std::remove_if(m_customCards.begin(), m_customCards.end(), [&](const ClinicalRecord& r) {
                return r.id == cardId;
            }),
            m_customCards.end()
        );
        m_banks[secIdx].erase(
            std::remove_if(m_banks[secIdx].begin(), m_banks[secIdx].end(), [&](const ClinicalRecord& r) {
                return r.id == cardId;
            }),
            m_banks[secIdx].end()
        );
    } else if (src->isEdited) {
        m_cardOverrides.remove(cardId);
        loadDefaultBanks();
    }

    if (m_selectedIds.contains(cardId)) {
        removeItemById(cardId);
    }

    m_indices[secIdx].build(m_banks[secIdx]);
    saveUserVault();
    executeSearch();
    return true;
}

QVariantMap ClinicalEngine::getCardDetails(const QString& cardId) const {
    QVariantMap map;
    const ClinicalRecord* r = findRecordById(cardId);
    if (!r) {
        return map;
    }
    map.insert(QStringLiteral("id"), r->id);
    map.insert(QStringLiteral("title"), r->title);
    map.insert(QStringLiteral("description"), r->description);
    map.insert(QStringLiteral("modality"), r->modality);
    map.insert(QStringLiteral("category"), r->category);
    map.insert(QStringLiteral("section"), static_cast<int>(r->section));
    map.insert(QStringLiteral("isCustom"), r->isCustom);
    map.insert(QStringLiteral("isEdited"), r->isEdited);
    map.insert(QStringLiteral("usageCount"), m_cardUsage.value(r->id, 0));
    return map;
}

void ClinicalEngine::incrementCardUsage(const QString& cardId) {
    if (cardId.isEmpty()) {
        return;
    }
    m_cardUsage[cardId] = m_cardUsage.value(cardId, 0) + 1;
    const ClinicalRecord* r = findRecordById(cardId);
    if (r && !r->modality.isEmpty()) {
        m_modalityUsage[r->modality] = m_modalityUsage.value(r->modality, 0) + 1;
    }
    saveUserVault();
}

} // namespace ClinicalCore

