#include "PCMatrix.h"

const PCMatrix &PCMatrix::calculate(const PCPitches &pcs){
    clear();
    size_t size = pcs.size();
    int (*matrixFunction)(int f, int s) = nullptr;
    switch (m_type)
    {
    case PCCalc::PCMUndefined:
    default:
        return *this;
    case PCCalc::PCMT:
        matrixFunction = tMatrixFunction;
        break;
    case PCCalc::PCMI:
        matrixFunction = iMatrixFunction;
        break;
    case PCCalc::PCMTyInv:
        matrixFunction = tMatrixFunction;
        break;
    case PCCalc::PCMIyInv:
        matrixFunction = iMatrixFunction;
        break;
    }
    if(!PCCalc::checkSetSize(size))
        return *this;
    m_matrixData.resize(size);
    m_x = pcs;
    m_x.normalize();
    m_y = m_x;
    if(m_type == PCCalc::PCMTyInv || m_type == PCCalc::PCMIyInv) m_y.invert().normalize();
    for(size_t i=0; i < size; ++i)
        for(size_t j=0; j < size; ++j)
            m_matrixData[i].push_back(matrixFunction(m_x[j], m_y[i]));
    return *this;
}

void PCMatrix::setType(PCCalc::MatrixType type){ m_type = type;}
const PCMatrixData &PCMatrix::getMatrixData() const{return m_matrixData;}    
const PCPitches &PCMatrix::getX() const{return m_x;}
const PCPitches &PCMatrix::getY() const{return m_y;}
size_t PCMatrix::size() const{return m_matrixData.size();}

void PCMatrix::clear(){
    m_matrixData.clear();
    m_x.clear();
    m_y.clear();
}

bool PCMatrix::operator==(const PCMatrixData &other) const{return m_matrixData == other;}
bool PCMatrix::operator!=(const PCMatrixData &other) const{return !(*this == other);}

std::ostream &operator<<(std::ostream &os, const PCMatrix &matrix){
    os << "{\n";
    for(size_t i=0; i < matrix.m_matrixData.size(); ++i){
        os<<"{";
        const PCVector &row = matrix.m_matrixData[i];
        for(size_t j=0; j < row.size(); ++j){
            os<<row[j];
            if(j != row.size() - 1) os << ", ";
        }
        if(i != matrix.m_matrixData.size() - 1) os<<"},\n";
        else os<<"}\n";
    }
    os<<"}.";
    return os;
}

int PCMatrix::tMatrixFunction(int f, int s){return PCCalc::pcNNorm(f - s);}
int PCMatrix::iMatrixFunction(int f, int s){return PCCalc::pcNNorm(f + s);}