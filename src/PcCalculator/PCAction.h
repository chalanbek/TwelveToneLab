#pragma once
#include <optional>
#include "PCDefines.h"
#include "PCResult.h"
#include "PdfState.h"
#include "MidiState.h"
#include "AnalysisState.h"
#include <utility>
#include <vector>

class PCContext;

class PCAction{
public:
    virtual ~PCAction() = default;

    virtual bool execute(PCContext &context) = 0;
    virtual void cancel(PCContext &context) = 0;
};

class PCSetAction : public PCAction{
public:
    bool execute(PCContext &context) final;
    void cancel(PCContext &context) final;

private:
    virtual void apply(PCContext &context) = 0;

    PCString m_previousInput;
};

class ApplySetInputAction final : public PCSetAction{
public:
    explicit ApplySetInputAction(const PCString &input);

private:
    void apply(PCContext &context) override;

    PCString m_input;
};

class ApplyForteNumberAction final : public PCSetAction{
public:
    explicit ApplyForteNumberAction(const PCString &number);

private:
    void apply(PCContext &context) override;

    PCString m_number;
};

class ApplyCheckBoxesAction final : public PCSetAction{
public:
    explicit ApplyCheckBoxesAction(const PCVector &pcs);

private:
    void apply(PCContext &context) override;

    PCVector m_pcs;
};

class AddPcAction final : public PCSetAction{
public:
    explicit AddPcAction(int pc);

private:
    void apply(PCContext &context) override;

    int m_pc;
};

class RemovePcAction final : public PCSetAction{
public:
    explicit RemovePcAction(int pc);

private:
    void apply(PCContext &context) override;

    int m_pc;
};

class TransposeAction final : public PCSetAction{
public:
    explicit TransposeAction(int steps);

private:
    void apply(PCContext &context) override;

    int m_steps;
};

class InvertAction final : public PCSetAction{
private:
    void apply(PCContext &context) override;
};

class ZMateAction final : public PCSetAction{
private:
    void apply(PCContext &context) override;
};

class ClearSetAction final : public PCSetAction{
private:
    void apply(PCContext &context) override;
};

class RecordResultAction final : public PCAction{
public:
    bool execute(PCContext &context) override;
    void cancel(PCContext &context) override;

private:
    std::optional<PCResult> m_result;
};

class DeleteResultAction final : public PCAction{
public:
    explicit DeleteResultAction(int index);

    bool execute(PCContext &context) override;
    void cancel(PCContext &context) override;

private:
    int m_index;
    std::optional<PCResult> m_removed;
};

class MoveResultAction final : public PCAction{
public:
    MoveResultAction(int from, int to);

    bool execute(PCContext &context) override;
    void cancel(PCContext &context) override;

private:
    int m_from;
    int m_to;
};

class EditDescriptionAction final : public PCAction{
public:
    EditDescriptionAction(int index, const PCString &description);

    bool execute(PCContext &context) override;
    void cancel(PCContext &context) override;

private:
    int m_index;
    PCString m_description;
    PCString m_previousDescription;
};

class ReplacePdfAction final : public PCAction{
public:
    explicit ReplacePdfAction(const PCString &path, PCBytesPtr data = nullptr);

    bool execute(PCContext &context) override;
    void cancel(PCContext &context) override;

private:
    PCString m_path;
    PCBytesPtr m_data;
    PdfState m_previous;
};

class AddPdfMarkAction final : public PCAction{
public:
    explicit AddPdfMarkAction(const PdfMark &mark);

    bool execute(PCContext &context) override;
    void cancel(PCContext &context) override;

private:
    PdfMark m_mark;
};

class SetPdfStyleAction final : public PCAction{
public:
    explicit SetPdfStyleAction(const PdfStyle &style);

    bool execute(PCContext &context) override;
    void cancel(PCContext &context) override;

private:
    PdfStyle m_style;
    PdfStyle m_previous;
};

class SetMidiSelectionAction final : public PCAction{
public:
    explicit SetMidiSelectionAction(const MidiState &state);

    bool execute(PCContext &context) override;
    void cancel(PCContext &context) override;

private:
    std::vector<int> m_tracks;
    double m_from;
    double m_to;
    MidiState m_previous;
};

class ReplaceMidiAction final : public PCAction{
public:
    explicit ReplaceMidiAction(const PCString &path, PCBytesPtr data = nullptr);

    bool execute(PCContext &context) override;
    void cancel(PCContext &context) override;

private:
    PCString m_path;
    PCBytesPtr m_data;
    MidiState m_previous;
};

class AddTextBlockAction final : public PCAction{
public:
    explicit AddTextBlockAction(const PCString &text = PCString());

    bool execute(PCContext &context) override;
    void cancel(PCContext &context) override;

private:
    PCString m_text;
    std::optional<AnalysisTextBlock> m_block;
};

class AddTextToCanvasAction final : public PCAction{
public:
    AddTextToCanvasAction(const PCString &text, int index);

    bool execute(PCContext &context) override;
    void cancel(PCContext &context) override;

private:
    PCString m_text;
    int m_index;
    int m_position = 0;
    std::optional<AnalysisTextBlock> m_block;
};

class DeleteTextBlockAction final : public PCAction{
public:
    explicit DeleteTextBlockAction(int id);

    bool execute(PCContext &context) override;
    void cancel(PCContext &context) override;

private:
    int m_id;
    int m_index = -1;
    AnalysisTextBlock m_block;
    std::vector<std::pair<int, AnalysisItem>> m_removedItems;
};

class EditTextBlockAction final : public PCAction{
public:
    EditTextBlockAction(int id, const PCString &text);

    bool execute(PCContext &context) override;
    void cancel(PCContext &context) override;

private:
    int m_id;
    PCString m_text;
    PCString m_previous;
};

class PlaceAnalysisItemAction final : public PCAction{
public:
    PlaceAnalysisItemAction(const AnalysisItem &item, int index);

    bool execute(PCContext &context) override;
    void cancel(PCContext &context) override;

private:
    AnalysisItem m_item;
    int m_index;
    int m_position = 0;
};

class RemoveAnalysisItemAction final : public PCAction{
public:
    explicit RemoveAnalysisItemAction(int index);

    bool execute(PCContext &context) override;
    void cancel(PCContext &context) override;

private:
    int m_index;
    AnalysisItem m_item;
};

class MoveAnalysisItemAction final : public PCAction{
public:
    MoveAnalysisItemAction(int from, int to);

    bool execute(PCContext &context) override;
    void cancel(PCContext &context) override;

private:
    int m_from;
    int m_to;
};
