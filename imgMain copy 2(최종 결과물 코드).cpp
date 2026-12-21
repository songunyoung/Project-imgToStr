#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <iostream>
#include <optional>
#include <string>
#include <vector>
#include <cstdlib>//정수절대값 구하기
using namespace std;

vector<vector<unsigned char>> scanImg2D(string filePass);
vector<vector<unsigned char>> imgR1Time(vector<vector<unsigned char>> img2Da);

//============================================
//주요인자 - 여길 수정해야 출력값이 바뀜
int fontReductionTime =1;//0,1,2값에 따라 96x96/48x48/24x24비트로 계산됨, 현재 2값에 대해선 모든 출력이 스페이스로 나오는 오류 발생
string intputFile = "tree.png";//"sky-5078664_1280.jpg","tree.png"
double goal =6;
//현재까진 1/1/6조합이 최선

//절대값형, 0/255 기준으로 음수는 전부 스페이스로 출력되고, 0일때는 극단적으로 뚜렷하고 하얗게 보임, 1 2 적당, 3부턴 꽤 흐려진다
//파우형 기준으로 5~7(보통 6)에서 뚜렷히 나옴. 전체적으로 파우형이 조금더 뚜렷함.
// 버킷 0, 1, 2, 3에 대응하는 근사 가로 너비(px, 96pt 기준 임시값)



int BUCKET_WIDTH[4] = {24, 42, 64, 88};

class AsciiGlyph {
    public:
    char ch_;
    int ascii_;
    int width_bucket_;
    vector<vector<unsigned char>> img;

    AsciiGlyph(char ch, int width_bucket)//버킷+ch+아스키
        : ch_(ch), ascii_(static_cast<unsigned char>(ch)), width_bucket_(width_bucket) {}

    //겟함수
    char ch() const{ return ch_; }
    int ascii() const{ return ascii_; }
    int width_bucket() const{ return width_bucket_; }
    const vector<vector<unsigned char>> getImg() const { return img; }
    //이미지 셋함수
    void setImg(const vector<vector<unsigned char>>& img2D) { img = img2D; }
    
};

class AsciiGlyphTable {
protected:
    vector<AsciiGlyph> glyphs_;

public:
    AsciiGlyphTable() {
        //1아스키정보 테이블 생성
        const string bucket0 = " !',.:;il|";
        const string bucket1 = "\"()-/[]fjt{}I";
        const string bucket2 = "$+0123456789<=>?\\^_`abceghknopqsuvxyz~";
        const string bucket3 = "#%&*@ABCDEFGHJKLMNPQRSTUVWXYZmw";

        glyphs_.reserve(95);//미리 할당
        for (int code = 32; code <= 126; ++code) {
            char c = static_cast<char>(code);
            int bucket = 2;
            if (bucket0.find(c) != string::npos) bucket = 0;
            else if (bucket1.find(c) != string::npos) bucket = 1;
            else if (bucket2.find(c) != string::npos) bucket = 2;
            else if (bucket3.find(c) != string::npos) bucket = 3;

            glyphs_.emplace_back(c, bucket);
        }

        //2이미지 추가
        string pass = "arial_glyphs/";
        string pileName = "asciiImg (";
        for(int i = 0; i <95; ++i){
            glyphs_[i].setImg(scanImg2D( pass + pileName + to_string(i+1) +string(").png") ));
            
            for(int j = 0; j < fontReductionTime; ++j){
                glyphs_[i].setImg(imgR1Time(glyphs_[i].img));
                for(int k =0 ; k<4;++k) BUCKET_WIDTH[4]/=2;
            }
        }

    }

    //전부반환all()
    const vector<AsciiGlyph> & all() const { return glyphs_; }

    //검색해서 반환 find_by_
    optional<AsciiGlyph> find_by_char(char c) const {
        int code = static_cast<unsigned char>(c);
        if (code < 32 || code > 126) return nullopt;
        return glyphs_[code - 32];
    }

    optional<AsciiGlyph> find_by_ascii(int code) const {
        if (code < 32 || code > 126) return nullopt;
        return glyphs_[code - 32];
    }

    //이미지 한 점 접근,
    //getPixel(int idx,int y,int x){return img[i][j]};

};


//파일 입력, 이미지 경로만 있으면 읽어지고, 흑백 이미지로 출력
vector<vector<unsigned char>> scanImg2D(string filePass = "butterfly_50jpg.jpg") {
    int width = 0, height = 0, channels = 0;

    unsigned char* imgDa = stbi_load(filePass.c_str(), &width, &height, &channels, 0);
    //cout << filePass << " 로드중... (" << width << "x" << height << ", ch=" << channels << ")\n";

    if (!imgDa || width <= 0 || height <= 0 || channels <= 0) {
        cerr << "이미지 로드 실패: " << filePass << "\n";
        if (imgDa) stbi_image_free(imgDa);
        return {};
    }

    vector<vector<unsigned char>> img2Da(
        static_cast<size_t>(height),
        vector<unsigned char>(static_cast<size_t>(width), 0)
    );

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            size_t idx = (static_cast<size_t>(y) * width + x) * static_cast<size_t>(channels);
            if (channels == 1 || channels == 2) {
                img2Da[y][x] = imgDa[idx];
            } else {
                int sum = static_cast<int>(imgDa[idx])
                        + static_cast<int>(imgDa[idx + 1])
                        + static_cast<int>(imgDa[idx + 2]);
                img2Da[y][x] = static_cast<unsigned char>(sum / 3);
            }
        }
    }

    stbi_image_free(imgDa);
    return img2Da;
}

// 세로 크기(height)가 Size보다 클 때 2x2 평균으로 절반씩 축소
void imgReduction(vector<vector<unsigned char>>& img2Da, int Size) {
    if (img2Da.empty() || img2Da[0].empty() || Size <= 0) return;

    int height = static_cast<int>(img2Da.size());
    int width = static_cast<int>(img2Da[0].size());

    while (height > Size && height >= 2 && width >= 2) {
        int new_h = height / 2;
        int new_w = width / 2;

        vector<vector<unsigned char>> reduced(
            static_cast<size_t>(new_h),
            vector<unsigned char>(static_cast<size_t>(new_w), 0)
        );

        for (int y = 0; y < new_h; ++y) {
            for (int x = 0; x < new_w; ++x) {
                int sum = static_cast<int>(img2Da[2 * y][2 * x])
                        + static_cast<int>(img2Da[2 * y][2 * x + 1])
                        + static_cast<int>(img2Da[2 * y + 1][2 * x])
                        + static_cast<int>(img2Da[2 * y + 1][2 * x + 1]);
                reduced[y][x] = static_cast<unsigned char>(sum / 4);
            }
        }

        img2Da = std::move(reduced);
        height = new_h;
        width = new_w;
    }
}

vector<vector<unsigned char>> imgR1Time(vector<vector<unsigned char>> img2Da) {
    if (img2Da.empty() || img2Da[0].empty()) exit(1);

    int height = static_cast<int>(img2Da.size());
    int width = static_cast<int>(img2Da[0].size());
    int new_h = height / 2;
    int new_w = width / 2;
    vector<vector<unsigned char>> reduced(
        static_cast<size_t>(new_h),
        vector<unsigned char>(static_cast<size_t>(new_w), 0)
    );

    for (int y = 0; y < new_h; ++y) {
        for (int x = 0; x < new_w; ++x) {
            int sum = static_cast<int>(img2Da[2 * y][2 * x])
                     + static_cast<int>(img2Da[2 * y][2 * x + 1])
                     + static_cast<int>(img2Da[2 * y + 1][2 * x])
                     + static_cast<int>(img2Da[2 * y + 1][2 * x + 1]);
            reduced[y][x] = static_cast<unsigned char>(sum / 4);
        }
    }
    img2Da = std::move(reduced);
    height = new_h;
    width = new_w;

    return img2Da;
}




//1/0변환. 한칸 주변 4칸과 자기칸을 비교해서 생성, 테두리는 계산x
vector<vector<unsigned char>> makeImg1D(vector<vector<unsigned char>> & img2Da){
    int width=img2Da[0].size(), height=img2Da.size();
    vector<vector<unsigned char>> img1Da(height-1, vector<unsigned char>(width-1, 0));
   
    cout << "goal값 = " <<goal <<endl;
    //절대값형
    /*
    for (int y = 1; y < height-1; ++y) {
        for (int x = 1; x < width-1; ++x) {
            if( double(abs(img2Da[y][x] - img2Da[y-1][x])+abs(img2Da[y][x] - img2Da[y+1][x])+abs(img2Da[y][x] - img2Da[y][x-1])+abs(img2Da[y][x] - img2Da[y][x+1])) /4 <=goal ){
                img1Da[y][x] = 0;
            }
            else{
                img1Da[y][x] = 255;        

            }
        }
    }
    */

    //파우형
    
    for (int y = 1; y < height-2; ++y) {
        for (int x = 1; x < width-2; ++x) {
            if( (pow(img2Da[y][x] - img2Da[y-1][x],2) + pow(img2Da[y][x] -img2Da[y+1][x],2)+ pow(img2Da[y][x] - img2Da[y][x-1],2)+pow(img2Da[y][x] - img2Da[y][x+1],2) ) /4 <=goal ){
                img1Da[y][x] = 20;
            }
            else{
                img1Da[y][x] = 235;        

            }
        }
    }

    return img1Da;
}

void oneToOne(const vector<vector<unsigned char>>& wantToTrans,
              const vector<AsciiGlyph>& all) {
    if (wantToTrans.empty() || wantToTrans[0].empty() || all.size() < 95) return;

    const int height = static_cast<int>(wantToTrans.size());
    const int width  = static_cast<int>(wantToTrans[0].size());
    int imgSize = all[0].getImg().size();

    cout << "폰트 사이즈 = "<<imgSize <<endl;

    for (int y = 0; y + imgSize <= height; y += imgSize) {
        for (int x = 0; x + imgSize <= width; ) {
            int bestIdx = 0;
            double bestScore = 1e30;

            for (int k = 0; k < 95; ++k) {
                const vector<vector<unsigned char>> glyphImg = all[k].getImg();
                if (static_cast<int>(glyphImg.size()) < imgSize) continue;

                int bucket = all[k].width_bucket();
                if (bucket < 0 || bucket > 3) bucket = 2;

                int halfW = BUCKET_WIDTH[bucket] / 2;
                int startJ = halfW;
                int endJ   = imgSize - halfW;
                if (startJ >= endJ) continue;

                long long errSum = 0;
                int count = 0;
                bool pruned = false;

                for (int i = 0; i < imgSize; ++i) {
                    if (static_cast<int>(glyphImg[i].size()) < imgSize) {
                        pruned = true;
                        break;
                    }
                    for (int j = startJ; j < endJ; ++j) {
                        int diff = static_cast<int>(wantToTrans[y + i][x + j])
                                 - static_cast<int>(glyphImg[i][j]);
                        errSum += static_cast<long long>(diff) * diff;
                        ++count;
                    }
                }

                if (pruned || count == 0) continue;

                double score = static_cast<double>(errSum) / count;

                if(k==0||k==53) //예외 문자, 스페이스랑 T에 경우엔 벌점을 2배 더줌, 안나오게 강제함
                {
                    score*=5;
                    score = 1e30;
                }

                if (score < bestScore) {
                    bestScore = score;
                    bestIdx = k;
                }
            }

            int bestBucket = all[bestIdx].width_bucket();
            if (bestBucket < 0 || bestBucket > 3) bestBucket = 2;

            cout << all[bestIdx].ch() << " ";
            x += BUCKET_WIDTH[bestBucket];
        }
        cout << '\n';
    }
    cout << ".....출력종료\n";
}

/*
1.문자이름 - 아스키번호 - 너비 
2.95개이미지 파일입력으로 - 흑백이미지 까지 추가
3.파일 입력, 크기 압축,
4.
*/
int main() {
    //1 2
    AsciiGlyphTable table;

    //3
    vector<vector<unsigned char>> wantToTrans = scanImg2D(intputFile);
    //imgReduction(wantToTrans,1000);
    wantToTrans=makeImg1D(wantToTrans);
    oneToOne(wantToTrans,table.all());
    return 0;
} 