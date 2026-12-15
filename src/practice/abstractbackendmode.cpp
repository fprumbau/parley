/*
    SPDX-FileCopyrightText: 2009 Frederik Gladhorn <gladhorn@kde.org>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "abstractbackendmode.h"
#include "prefs.h"
#include <QDebug>

using namespace Practice;

AbstractBackendMode::AbstractBackendMode(Practice::AbstractFrontend *frontend, QObject *parent)
    : QObject(parent)
    , m_frontend(frontend)
{
}

bool AbstractBackendMode::setTestEntry(TestEntry *current)
{
    m_current = current;
    // this default implementation sets up the frontend with the normal word
    KEduVocTranslation *translation = m_current->entry()->translation(m_current->languageFrom());
    if (!translation->text().isEmpty()) {
        m_frontend->setQuestion(translation->text());
    } else if (!translation->imageUrl().isEmpty()) {
        m_frontend->setQuestion(translation->imageUrl());
    }
    m_frontend->setSolution(m_current->entry()->translation(m_current->languageTo())->text());
    if (Prefs::practiceSoundEnabled() == true) {
        m_frontend->setQuestionSound(m_current->entry()->translation(m_current->languageFrom())->soundUrl());
        m_frontend->setSolutionSound(m_current->entry()->translation(m_current->languageTo())->soundUrl());
    }
    m_frontend->setQuestionPronunciation(m_current->entry()->translation(m_current->languageFrom())->pronunciation());
    m_frontend->setSolutionPronunciation(m_current->entry()->translation(m_current->languageTo())->pronunciation());

    return true;
}

grade_t Practice::AbstractBackendMode::currentPreGradeForEntry() const
{
    return m_current->entry()->translation(m_current->languageTo())->preGrade();
}

grade_t Practice::AbstractBackendMode::currentGradeForEntry() const
{
    return m_current->entry()->translation(m_current->languageTo())->grade();
}

void Practice::AbstractBackendMode::updateGrade(KEduVocText &text, bool isCorrectAnswer, bool hasNoPreviousBadAnswers)
{
    const quint32 RELEARN_MARKER = 7; // Marker im interval-Feld für „war Grade 7“

    if (isCorrectAnswer) {
        if (hasNoPreviousBadAnswers) {
            if (text.grade() == KV_NORM_GRADE) {
                if (text.preGrade() == KV_NORM_GRADE) {
                    // Neue Vokabel, schon bekannt → direkt auf Grade 2
                    text.setPreGrade(KV_NORM_GRADE);
                    text.setGrade(KV_LEV2_GRADE);
                } else if (text.preGrade() == KV_MAX_GRADE) {
                    // Pregrade-Zyklus abgeschlossen
                    if (text.interval() == RELEARN_MARKER) {
                        // War eine Wiederholung einer ausgelernten Vokabel → zurück auf 7
                        text.setGrade(KV_MAX_GRADE);
                        text.setPreGrade(KV_NORM_GRADE);
                        text.setInterval(0);
                    } else {
                        // Normaler Abschluss → Grade 1
                        text.setPreGrade(KV_NORM_GRADE);
                        text.setGrade(KV_LEV1_GRADE);
                    }
                } else {
                    // Pregrade weiter erhöhen
                    text.setPreGrade(text.preGrade() + 1);
                }
            } else {
                // Normaler Grade-Aufstieg
                text.incGrade();
            }
        }
    } else {
        // Fehler
        if (Prefs::insertPregradeCycleOnError() && text.grade() == KV_MAX_GRADE) {
            // Ausgelernte Vokabel → Pregrade-Zyklus einschieben
            text.setInterval(RELEARN_MARKER);
            text.setGrade(KV_NORM_GRADE);
            text.setPreGrade(KV_LEV1_GRADE);
            text.incBadCount();
        } else if (Prefs::insertPregradeCycleOnError()) {
            // Option aktiv, aber noch nicht auf 7 → bisheriges Soft-Verhalten (eine Stufe runter)
            if (text.grade() > KV_NORM_GRADE) {
                text.setGrade(text.grade() - 1);
            } else if (text.preGrade() > KV_NORM_GRADE) {
                text.setPreGrade(text.preGrade() - 1);
            }
            text.incBadCount();
        } else {
            // Original: kompletter Reset
            text.setPreGrade(KV_LEV1_GRADE);
            text.setGrade(KV_NORM_GRADE);
            text.incBadCount();
        }
    }
}

// ----------------------------------------------------------------
//                         protected methods
void Practice::AbstractBackendMode::updateGrades()
{
    KEduVocTranslation *translation = m_current->entry()->translation(m_current->languageTo());

    translation->incPracticeCount();
    translation->setPracticeDate(QDateTime::currentDateTime());

    updateGrade(*translation, m_frontend->resultState() == AbstractFrontend::AnswerCorrect, m_current->statisticBadCount() == 0);
}

#include "moc_abstractbackendmode.cpp"
