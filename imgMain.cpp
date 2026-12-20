

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <iostream>
#include <optional>
#include <string>
#include <vector>
#include <cmath>//정수절대값 구하기
using namespace std;

vector<vector<unsigned char>> scanImg2D(string filePass);

// 버킷 0, 1, 2, 3에 대응하는 근사 가로 너비(px, 96pt 기준 임시값)
const int BUCKET_WIDTH[4] = {24, 42, 64, 88};

class AsciiGlyph {
public:
    char ch;
    int ascii;
    int WBucket;
    int W, H;
    vector<vector<unsigned char>> img;

    AsciiGlyph(char ch, int width_bucket)//버킷+ch+아스키
        : ch(ch), ascii(static_cast<unsigned char>(ch)), WBucket(width_bucket) {}

    //겟함수
    char Gah() { return ch; }
    int Gascii() { return ascii; }
    int GWBucket() { return WBucket; }
    vector<vector<unsigned char>> getImg()  { return img; }
    //이미지 셋함수
    void SImg( vector<vector<unsigned char>> img2D) { img = img2D; }
    void SWH( int newW, int newH) { W= newW; H= newH; }
};

class AsciiGlyphTable {
public:
    vector<AsciiGlyph> glyphs_;
    AsciiGlyphTable() {
        //1아스키정보 테이블 생성
         string bucket0 = " !',.:;il|";
         string bucket1 = "\"()-/[]fjt{}I";
         string bucket2 = "$+0123456789<=>?\\^_`abceghknopqsuvxyz~";
         string bucket3 = "#%&*@ABCDEFGHJKLMNPQRSTUVWXYZmw";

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
            glyphs_[i].SImg(scanImg2D( pass + pileName + to_string(i+1) +string(").png") ));
        }

    }

    //전부반환all()
    vector<AsciiGlyph>  all()  { return glyphs_; }

    //검색해서 반환 find_by_
    optional<AsciiGlyph> find_by_char(char c)  {
        int code = static_cast<unsigned char>(c);
        if (code < 32 || code > 126) return nullopt;
        return glyphs_[code - 32];
    }

    optional<AsciiGlyph> find_by_ascii(int code)  {
        if (code < 32 || code > 126) return nullopt;
        return glyphs_[code - 32];
    }
};


//파일 입력, 이미지 경로만 있으면 읽어지고, 흑백 이미지로 출력
vector<vector<unsigned char>> scanImg2D(string filePass= "butterfly_50jpg.jpg") {
    int width = 0, height = 0, channels = 0;
    
    // 1. 이미지 파일 로드 (JPEG, PNG, TGA, BMP 등의 이미지 포맷)
    //각 픽셀의 256 컬러 RGB 값들이 저장되는 배열
    // req_desired_channels가 0이면 원본 채널 유지 (RGB는 3, RGBA는 4)
    // 결로중 한국어가 있으면 실패할수 있음...
    unsigned char* imgDa = stbi_load(filePass.c_str(), &width, &height, &channels, 0);//""안에 이미지
    cout << filePass.c_str() << " 로드중... " << endl;
   
    if (!imgDa || width <= 0 || height <= 0 || channels <= 0) {
        cout << "파일을 찾을 수 없습니다." <<endl;
        stbi_image_free(imgDa);
        exit(1);
    }

    // 2. 벡터 배열화, 흑백으로 바로 변환
    //size_t 란게 배열인덱스 표현하기 좋다더라.
    //unsigned char 0 ~ 255 1바이트의 자료형
    vector<vector<unsigned char>> img2Da(static_cast<size_t>(height),vector<unsigned char>(static_cast<size_t>(width), 0));
    
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            size_t idx = (static_cast<size_t>(y) * width + x) * static_cast<size_t>(channels);
            if (channels == 1 || channels == 2) {
                img2Da[y][x] = imgDa[idx];
            } else {
                int sum = static_cast<int>(imgDa[idx]) + static_cast<int>(imgDa[idx + 1]) + static_cast<int>(imgDa[idx + 2]);
                img2Da[y][x] = static_cast<unsigned char>(sum / 3);
            }
        }
    }

    // 3. imgDa가 할당한 메모리 해제
    stbi_image_free(imgDa);

    return img2Da;
}


////////////////////////////////////////////
/////////////////////////////////


//세로크기 n~2n사이즈로 압축, 그 벡터 자체를 줄임.
void reductForSize(vector<vector<unsigned char>> & img2Da,int Size){
    int width= static_cast<int>(img2Da[0].size()), height=static_cast<int>(img2Da.size());

    while( height < Size){
        height/=2;
        width/=2;
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                
                img2Da[y][x] = (img2Da[2*y][2*x] + img2Da[2*y][2*x+1] + img2Da[2*y+1][2*x] + img2Da[2*y+1][2*x+1]) / 4;
            }
        }
    }
    //실제 데이터 사이즈도 줄이기
    img2Da.resize(height);
    for (auto row : img2Da) {
        row.resize(width); 
    }
}

void reductForTime(vector<vector<unsigned char>> & img2Da,int time){
    int width=img2Da[0].size(), height=img2Da.size();

    for(int i = 0 ;i< time ;++i){
        height/=2;
        width/=2;
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                
                img2Da[y][x] = (img2Da[2*y][2*x] + img2Da[2*y][2*x+1] + img2Da[2*y+1][2*x] + img2Da[2*y+1][2*x+1]) / 4;
            }
        }
    }
    //실제 데이터 사이즈도 줄이기
    img2Da.resize(height);
    for (auto row : img2Da) {
        row.resize(width); 
    }
}


//1/0변환. 한칸 주변 4칸과 자기칸을 비교해서 생성, 테두리는 계산x
void makeImg1D(vector<vector<unsigned char>> & img2Da){
    int width=img2Da[0].size(), height=img2Da.size();
    vector<vector<unsigned char>> img1Da(height-1, vector<unsigned char>(width-1, 0));
    long long int goal;

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            goal += img2Da[y][x];
        }
    }
    goal /= (height*width); //goal은 모든 화소의 평균?
    cout << "여기까진 실행됨" <<goal <<endl;

    //절대값형
    for (int y = 1; y < height-1; ++y) {
        for (int x = 1; x < width-1; ++x) {
            if( (abs(img2Da[y][x] - img2Da[y-1][x])+abs(img2Da[y][x] - img2Da[y+1][x])+abs(img2Da[y][x] - img2Da[y][x-1])+abs(img2Da[y][x] - img2Da[y][x+1])) /4 <=goal ){
                img1Da[y][x] = 0;
            }
            else{
                img1Da[y][x] = 255;        

            }
        }
    }

    //파우형
    /*
    for (int y = 1; y < height-1; ++y) {
        for (int x = 1; x < width-1; ++x) {
            if( (pow(img2Da[y][x] - img2Da[y-1][x],2) + pow(img2Da[y][x] -img2Da[y+1][x],2)+ pow(img2Da[y][x] - img2Da[y][x-1],2)+pow(img2Da[y][x] - img2Da[y][x+1],2) ) /4 <=goal ){
                img1Da[y][x] = 0;
            }
            else{
                img1Da[y][x] = 255;        

            }
        }
    }
    */
    
    width -=2;
    height -=2;
    img2Da = move(img1Da);
    img2Da.resize(height);
    for (auto row : img2Da) {
        row.resize(width); 
    }
}



void oneToOne(const vector<vector<unsigned char>>& wantToTrans,
              const vector<AsciiGlyph>& all) {
    if (wantToTrans.empty() || wantToTrans[0].empty() || all.size() < 95) return;

    const int height = static_cast<int>(wantToTrans.size());
    const int width  = static_cast<int>(wantToTrans[0].size());

    for (int y = 0; y + 96 <= height; y += 96) {
        for (int x = 0; x + 96 <= width; ) {
            int bestIdx = 0;
            double bestScore = 1e30;

            for (int k = 0; k < 95; ++k) {
                const vector<vector<unsigned char>> glyphImg = all[k].getImg();
                if (static_cast<int>(glyphImg.size()) < 96) continue;

                int bucket = all[k].width_bucket();
                if (bucket < 0 || bucket > 3) bucket = 2;

                int halfW = BUCKET_WIDTH[bucket] / 2;
                int startJ = halfW;
                int endJ   = 96 - halfW;
                if (startJ >= endJ) continue;

                long long errSum = 0;
                int count = 0;
                bool pruned = false;

                for (int i = 0; i < 96; ++i) {
                    if (static_cast<int>(glyphImg[i].size()) < 96) {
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
                if (score < bestScore) {
                    bestScore = score;
                    bestIdx = k;
                }
            }

            int bestBucket = all[bestIdx].width_bucket();
            if (bestBucket < 0 || bestBucket > 3) bestBucket = 2;

            cout << all[bestIdx].ch();
            x += BUCKET_WIDTH[bestBucket];
        }
        cout << '\n';
    }
    cout << ".....출력종료\n";
}
/*
void oneToOne( vector<vector<unsigned char>> wantToTrans, vector<AsciiGlyph> all){
    int width = wantToTrans[0].size(), height=wantToTrans.size();
    long long int revereScore;
    long long int RSbest=0;
    int Bidx=0;
    bool newB = true;

    for (int y = 0; y < height; y+96) {
        for (int x = 0; x < width;) {
            for (int i = 0; i < 96; ++i) {
                    for (int j = 0+BUCKET_WIDTH[all[0].GWBucket()]/2; j < 96-BUCKET_WIDTH[all[0].GWBucket()]/2; ++j) {
                        revereScore += (wantToTrans[y+i][x+j] + all[0].img[i][j])*(wantToTrans[y+i][x+j] + all[0].img[i][j])/BUCKET_WIDTH[0];
                    }
                }
            RSbest=revereScore;

            for (int k = 1; k < 95; ++k) {//글자 94개 반복문
                revereScore=0;
                newB=true;
                for (int i = 0; i < 96; ++i) {
                    for (int j = 0+BUCKET_WIDTH[all[k].GWBucket()]/2; j < 96-BUCKET_WIDTH[all[k].GWBucket()]/2; ++j) {
                        revereScore += (wantToTrans[y+i][x+j] + all[k].img[i][j])*(wantToTrans[y+i][x+j] + all[k].img[i][j])/BUCKET_WIDTH[all[k].GWBucket()];
                        if(revereScore>RSbest){
                            newB =false;
                            break;
                        }
                    }
                    if(revereScore>RSbest) break;
                }
                if(newB){
                    RSbest=revereScore;
                    Bidx=k;
                }
            }

            x+=BUCKET_WIDTH[all[Bidx].GWBucket];
            cout << all[Bidx].Gch();

        }
        cout << endl;
    }
    cout << ".....출력종료" << endl;
}
*/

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
    vector<vector<unsigned char>> wantToTrans = scanImg2D("butterfly_50jpg.jpg");
    //imgReduction(wantToTrans,1000);

    oneToOne(wantToTrans,table.all());
    return 0;
} 