#include "PCProject.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <set>

namespace {
constexpr char kMagic[4] = {'T', 'T', 'L', 'P'};
constexpr std::size_t kHeaderSize = 16;
constexpr std::size_t kFooterSize = 4;
constexpr int kMinLineWidth = 1;
constexpr int kMaxLineWidth = 20;
constexpr int kMinFontSize  = 6;
constexpr int kMaxFontSize  = 72;
constexpr std::uint32_t kMatrixItemsVersion = 2;
constexpr std::uint8_t kMatrixItemType = 2;

std::uint32_t crc32(const std::uint8_t *data, std::size_t size){
    static const std::array<std::uint32_t, 256> table = []{
        std::array<std::uint32_t, 256> t{};
        for(std::uint32_t i = 0; i < 256; ++i){
            std::uint32_t c = i;
            for(int k = 0; k < 8; ++k) c = (c & 1u) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
            t[i] = c;
        }
        return t;
    }();
    std::uint32_t crc = 0xFFFFFFFFu;
    for(std::size_t i = 0; i < size; ++i) crc = table[(crc ^ data[i]) & 0xFFu] ^ (crc >> 8);
    return ~crc;
}

PCString baseName(const PCString &path){
    const std::size_t pos = path.find_last_of("/\\");
    return pos == PCString::npos ? path : path.substr(pos + 1);
}

bool validSetType(int value){
    return value == -1 || (value >= 3 && value <= 9);
}

bool validMatrixItem(const AnalysisItem &item){
    if(item.matrixType < static_cast<int>(PCCalc::PCMT) || item.matrixType > static_cast<int>(PCCalc::PCMIyInv))
        return false;
    if(item.pcs.size() < 3 || item.pcs.size() > 9) return false;
    std::set<int> seen;
    for(int pc : item.pcs)
        if(pc < 0 || pc > 11 || !seen.insert(pc).second) return false;
    return true;
}

class Writer{
public:
    void u8(std::uint8_t value){ m_data.push_back(value); }

    void u32(std::uint32_t value){
        for(int i = 0; i < 4; ++i) m_data.push_back(static_cast<std::uint8_t>((value >> (8 * i)) & 0xFFu));
    }

    void u64(std::uint64_t value){
        for(int i = 0; i < 8; ++i) m_data.push_back(static_cast<std::uint8_t>((value >> (8 * i)) & 0xFFu));
    }

    void i32(int value){ u32(static_cast<std::uint32_t>(value)); }

    void f64(double value){
        std::uint64_t bits = 0;
        std::memcpy(&bits, &value, sizeof(bits));
        u64(bits);
    }

    void count(std::size_t value){ u32(static_cast<std::uint32_t>(value)); }

    void str(const PCString &value){
        count(value.size());
        m_data.insert(m_data.end(), value.begin(), value.end());
    }

    void bytes(const PCBytes &value){
        u64(static_cast<std::uint64_t>(value.size()));
        m_data.insert(m_data.end(), value.begin(), value.end());
    }

    void ints(const PCVector &value){
        count(value.size());
        for(int item : value) i32(item);
    }

    PCBytes take(){ return std::move(m_data); }

private:
    PCBytes m_data;
};

class Reader{
public:
    Reader(const std::uint8_t *data, std::size_t size) : m_data(data), m_size(size){}

    bool ok() const{ return m_ok; }
    std::size_t left() const{ return m_size - m_pos; }

    std::uint8_t u8(){
        if(left() < 1){
            m_ok = false;
            return 0;
        }
        return m_data[m_pos++];
    }

    std::uint32_t u32(){
        if(left() < 4){
            m_ok = false;
            m_pos = m_size;
            return 0;
        }
        std::uint32_t value = 0;
        for(int i = 0; i < 4; ++i) value |= static_cast<std::uint32_t>(m_data[m_pos++]) << (8 * i);
        return value;
    }

    std::uint64_t u64(){
        if(left() < 8){
            m_ok = false;
            m_pos = m_size;
            return 0;
        }
        std::uint64_t value = 0;
        for(int i = 0; i < 8; ++i) value |= static_cast<std::uint64_t>(m_data[m_pos++]) << (8 * i);
        return value;
    }

    int i32(){ return static_cast<int>(u32()); }

    double f64(){
        const std::uint64_t bits = u64();
        double value = 0.0;
        std::memcpy(&value, &bits, sizeof(value));
        return value;
    }

    std::uint32_t count(std::size_t minItemSize){
        const std::uint32_t value = u32();
        if(!m_ok) return 0;
        if(value > left() / minItemSize){
            m_ok = false;
            return 0;
        }
        return value;
    }

    PCString str(){
        const std::uint32_t size = u32();
        if(!m_ok) return PCString();
        if(size > left()){
            m_ok = false;
            return PCString();
        }
        PCString value(reinterpret_cast<const char *>(m_data + m_pos), size);
        m_pos += size;
        return value;
    }

    PCBytes bytes(){
        const std::uint64_t size = u64();
        if(!m_ok) return PCBytes();
        if(size > left()){
            m_ok = false;
            return PCBytes();
        }
        PCBytes value(m_data + m_pos, m_data + m_pos + size);
        m_pos += static_cast<std::size_t>(size);
        return value;
    }

    PCVector ints(){
        const std::uint32_t size = count(4);
        PCVector value;
        for(std::uint32_t i = 0; i < size && m_ok; ++i) value.push_back(i32());
        return value;
    }

private:
    const std::uint8_t *m_data;
    std::size_t m_size;
    std::size_t m_pos = 0;
    bool m_ok = true;
};

void writePayload(Writer &w, const PCSnapshot &s){
    w.ints(s.set);
    w.str(s.userSetInput);
    w.str(s.userForteNumberInput);
    w.i32(static_cast<int>(s.matrixType));
    w.i32(static_cast<int>(s.subsetsType));
    w.i32(static_cast<int>(s.supsetsType));

    w.i32(s.nextResultId);
    w.count(s.results.size());
    for(const PCResultRecord &record : s.results){
        w.i32(record.id);
        w.ints(record.pcs);
        w.str(record.description);
    }

    const bool hasPdf = s.pdf.data != nullptr;
    w.u8(hasPdf ? 1 : 0);
    if(hasPdf){
        w.str(baseName(s.pdf.path));
        w.bytes(*s.pdf.data);
        w.count(s.pdf.marks.size());
        for(const PdfMark &mark : s.pdf.marks){
            w.u8(mark.type == PdfMark::Type::Text ? 1 : 0);
            w.i32(mark.page);
            w.f64(mark.x);
            w.f64(mark.y);
            w.f64(mark.width);
            w.f64(mark.height);
            w.str(mark.text);
            w.u32(mark.color);
            w.i32(mark.size);
        }
    }
    w.u32(s.pdfStyle.color);
    w.i32(s.pdfStyle.lineWidth);
    w.i32(s.pdfStyle.fontSize);

    const bool hasMidi = s.midi.data != nullptr;
    w.u8(hasMidi ? 1 : 0);
    if(hasMidi){
        w.str(baseName(s.midi.path));
        w.bytes(*s.midi.data);
        w.ints(s.midi.tracks);
        w.f64(s.midi.from);
        w.f64(s.midi.to);
        w.u8(s.midi.configured ? 1 : 0);
    }

    w.i32(s.analysis.nextTextId);
    w.count(s.analysis.texts.size());
    for(const AnalysisTextBlock &block : s.analysis.texts){
        w.i32(block.id);
        w.str(block.text);
    }
    w.count(s.analysis.canvas.size());
    for(const AnalysisItem &item : s.analysis.canvas){
        w.u8(static_cast<std::uint8_t>(item.type));
        w.i32(item.refId);
        if(item.type == AnalysisItem::Type::Matrix){
            w.i32(item.matrixType);
            w.ints(item.pcs);
        }
    }
}

bool readPayload(Reader &r, PCSnapshot &s, std::uint32_t version){
    s.set = r.ints();
    s.userSetInput = r.str();
    s.userForteNumberInput = r.str();

    const int matrix = r.i32();
    const int subsets = r.i32();
    const int supsets = r.i32();
    if(!r.ok()) return false;
    if(matrix < static_cast<int>(PCCalc::PCMUndefined) || matrix > static_cast<int>(PCCalc::PCMIyInv)) return false;
    if(!validSetType(subsets) || !validSetType(supsets)) return false;
    s.matrixType = static_cast<PCCalc::MatrixType>(matrix);
    s.subsetsType = static_cast<PCCalc::SetType>(subsets);
    s.supsetsType = static_cast<PCCalc::SetType>(supsets);

    s.nextResultId = r.i32();
    const std::uint32_t resultCount = r.count(12);
    std::set<int> resultIds;
    int maxResultId = 0;
    for(std::uint32_t i = 0; i < resultCount && r.ok(); ++i){
        PCResultRecord record;
        record.id = r.i32();
        record.pcs = r.ints();
        record.description = r.str();
        if(!r.ok() || record.id <= 0 || !resultIds.insert(record.id).second) return false;
        maxResultId = std::max(maxResultId, record.id);
        s.results.push_back(std::move(record));
    }
    s.nextResultId = std::max({s.nextResultId, maxResultId + 1, 1});

    const std::uint8_t hasPdf = r.u8();
    if(!r.ok() || hasPdf > 1) return false;
    if(hasPdf){
        s.pdf.path = r.str();
        s.pdf.data = std::make_shared<const PCBytes>(r.bytes());
        const std::uint32_t markCount = r.count(49);
        for(std::uint32_t i = 0; i < markCount && r.ok(); ++i){
            PdfMark mark;
            const std::uint8_t type = r.u8();
            mark.page = r.i32();
            mark.x = r.f64();
            mark.y = r.f64();
            mark.width = r.f64();
            mark.height = r.f64();
            mark.text = r.str();
            mark.color = r.u32();
            mark.size = r.i32();
            if(!r.ok() || type > 1 || mark.page < 0 || mark.size < 1) return false;
            if(!std::isfinite(mark.x) || !std::isfinite(mark.y) || !std::isfinite(mark.width) || !std::isfinite(mark.height))
                return false;
            mark.type = type == 1 ? PdfMark::Type::Text : PdfMark::Type::Rectangle;
            s.pdf.marks.push_back(std::move(mark));
        }
    }
    s.pdfStyle.color = r.u32();
    s.pdfStyle.lineWidth = std::clamp(r.i32(), kMinLineWidth, kMaxLineWidth);
    s.pdfStyle.fontSize = std::clamp(r.i32(), kMinFontSize, kMaxFontSize);

    const std::uint8_t hasMidi = r.u8();
    if(!r.ok() || hasMidi > 1) return false;
    if(hasMidi){
        s.midi.path = r.str();
        s.midi.data = std::make_shared<const PCBytes>(r.bytes());
        s.midi.tracks = r.ints();
        s.midi.from = r.f64();
        s.midi.to = r.f64();
        const std::uint8_t configured = r.u8();
        if(!r.ok() || configured > 1) return false;
        if(!std::isfinite(s.midi.from) || !std::isfinite(s.midi.to) || s.midi.from < 0.0 || s.midi.to < 0.0) return false;
        for(int track : s.midi.tracks)
            if(track < 0) return false;
        s.midi.configured = configured == 1;
    }

    s.analysis.nextTextId = r.i32();
    const std::uint32_t textCount = r.count(8);
    std::set<int> textIds;
    int maxTextId = 0;
    for(std::uint32_t i = 0; i < textCount && r.ok(); ++i){
        AnalysisTextBlock block;
        block.id = r.i32();
        block.text = r.str();
        if(!r.ok() || block.id <= 0 || !textIds.insert(block.id).second) return false;
        maxTextId = std::max(maxTextId, block.id);
        s.analysis.texts.push_back(std::move(block));
    }
    s.analysis.nextTextId = std::max({s.analysis.nextTextId, maxTextId + 1, 1});

    const std::uint8_t maxItemType = version >= kMatrixItemsVersion ? kMatrixItemType : 1;
    const std::uint32_t canvasCount = r.count(5);
    for(std::uint32_t i = 0; i < canvasCount && r.ok(); ++i){
        const std::uint8_t type = r.u8();
        AnalysisItem item;
        item.refId = r.i32();
        if(!r.ok() || type > maxItemType) return false;
        item.type = static_cast<AnalysisItem::Type>(type);
        if(type == kMatrixItemType){
            item.matrixType = r.i32();
            item.pcs = r.ints();
            if(!r.ok() || !validMatrixItem(item)) return false;
        }
        s.analysis.canvas.push_back(std::move(item));
    }
    return r.ok();
}
}

namespace PCProject{

PCBytes serialize(const PCSnapshot &snapshot){
    Writer payload;
    writePayload(payload, snapshot);
    const PCBytes body = payload.take();

    Writer file;
    for(char c : kMagic) file.u8(static_cast<std::uint8_t>(c));
    file.u32(kFormatVersion);
    file.u64(static_cast<std::uint64_t>(body.size()));
    PCBytes result = file.take();
    result.insert(result.end(), body.begin(), body.end());

    Writer footer;
    footer.u32(crc32(body.data(), body.size()));
    const PCBytes tail = footer.take();
    result.insert(result.end(), tail.begin(), tail.end());
    return result;
}

std::optional<PCSnapshot> parse(const PCBytes &data, Error *error){
    auto fail = [error](Error value){
        if(error) *error = value;
        return std::optional<PCSnapshot>();
    };
    if(error) *error = Error::None;

    if(data.size() < sizeof(kMagic) || std::memcmp(data.data(), kMagic, sizeof(kMagic)) != 0)
        return fail(Error::NotProject);
    if(data.size() < kHeaderSize + kFooterSize) return fail(Error::Corrupted);

    Reader header(data.data() + sizeof(kMagic), kHeaderSize - sizeof(kMagic));
    const std::uint32_t version = header.u32();
    const std::uint64_t payloadSize = header.u64();
    if(version < 1 || version > kFormatVersion) return fail(Error::UnsupportedVersion);
    if(payloadSize != data.size() - kHeaderSize - kFooterSize) return fail(Error::Corrupted);

    const std::uint8_t *payload = data.data() + kHeaderSize;
    Reader footer(payload + payloadSize, kFooterSize);
    if(footer.u32() != crc32(payload, static_cast<std::size_t>(payloadSize))) return fail(Error::Corrupted);

    Reader reader(payload, static_cast<std::size_t>(payloadSize));
    PCSnapshot snapshot;
    if(!readPayload(reader, snapshot, version) || reader.left() != 0) return fail(Error::Corrupted);
    return snapshot;
}

}
