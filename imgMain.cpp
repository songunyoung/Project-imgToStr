
//12.19많은걸 함


/*
2. 가로 폭 기준 실전 분류 예시
텍스트로 줄을 맞출 때 가장 흔히 쓰는 가로 그룹은 대략 이렇게 나뉩니다.

초박형 (Thin): ' ', '.', ',', ':', ';', '\'', '!', '|', 'i', 'l'
협폭 (Narrow): 'I', 'j', 'r', 't', 'f', '(', ')', '[', ']', '-', '/'
중간 (Medium): 대부분의 소문자, 숫자, '=', '+', '?'
광폭 (Wide): 대부분의 대문자, 'm', 'w', '~', '^'
초광폭 (Extra-wide): 'W', 'M', '@', '%', '#'
Bucket 0 (27 chars): 'ijl| !,./:;I[\
Bucket 1 (40 chars): ^Jcksvxyz#$0123
Bucket 2 (23 chars): FTZ&ABEKPSVXYCD
Bucket 3 (5 chars): Mm%W@


1.	이미지를 배열로 바꿔 읽는 기능, 이게 c++에서 어떻게 되는건지 찾아봐야한다. 배열로 바꿀수 있으면 흑백으로 바꾸는 기능은 for문정도로 빠르게 구현할수 있을것이다.
2.	크기 압축기능, 주변 배열 4칸을 1칸으로 바꾸는 등의 기능, 예시는 4칸이나 세로축, 폰트의 이미지 배열에 따라 1 4 9 16이렇게 n제곱수로 바꾸는것도 가능해야한다.
27에 작성하려고 했지만, 휴일이 있느니 23을 금요일부터 작성해서 일요일날 업로드

3.	주변 배열 n^2수를 비교해서 그 부분을 1로 표현할지, 다만 이 1/0변환과정에도 크기가 압축되어야 할지 의문이다.
4.	일단 123번의 기능으로 폰트의 이미지를 1/0으로 바꾸고, 그 이미지들의 리스트를 코드에 내장해야한다. 이 이미지가 코드 변환의 기준이 될것이다. 이 폰트는 (세로너비는 전부 동일하나 가로너비가 각자 다르기에) 가로너비에 대한 정보와 이미지를 담을 2차원 배열이 한세트인 클래스로 저장되어야 할것이다.
5.	그리고 실제로 변환할 이미지를 다운받아서 폰트의 이미지랑 비교하여 가장 맞을 이미지를 출력하는방식이 될것이다. 이때 가로너비를 기준으로 일치도를 계산하는 기능, (공백을 _ / 것을 우선적으로 검색하는 등)의 최적화도 해야할 것이다.

*/
//아스키아트 https://www.jhnsoft.co.kr/asciiart-generator/
//기준은 arial font
// abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!@#$%^&*()_+-=~`[]{}|;:'",.<>?/\\

/*
ai가 알려주는 기본적인 아스키 아트
세로2x1비트의 밝기를 계산해서 한 글자로 바꾸는 방식
ㅡ추천 문자 집합 (어두움 → 밝음)
기본 10단계 (빠르고 깔끔함): @%#*+=-:. 
세밀한 단계 (계조 표현 강화): $@B%8&WM#*oahkbdpqwmZO0QLCJUYXzcvunxrjft/\|()1{}[]?-_+~<>i!lI;:,"^'. `

3. 구현 순서 (파이프라인)
입력 처리: 이미지 파일 경로를 받고, 가로 출력 너비(예: 80~120자)와 반전 여부를 옵션으로 받습니다.
리사이징: 목표 가로 길이에 맞춰 세로 길이를 계산합니다. 예를 들어 문자 세로/가로 비율 보정 계수를 0.5로 잡으면 new_height = int(orig_height * (new_width / orig_width) * 0.5) 형태로 맞춥니다.
밝기 계산 및 문자 선택: 각 픽셀의 밝기 값을 0.0 ~ 1.0 또는 0 ~ 255로 정규화한 뒤, 문자 배열 길이에 비례하는 인덱스를 골라 문자열로 누적합니다.
출력: 행 단위로 줄바꿈(\n)을 넣어 콘솔에 출력하거나 .txt 파일로 저장합니다.
*/

//텍스트로 변환한 이미지를 텍스트 파일 하나에 저장하는 기능을
//폰트 개체
//이름이자 변환될 문자'', 이미지 자체의 높이(얜 모든 글자가 동일한가?), 너비, 10이미지벡터
//12.18 arial_glyphs 폴더의 이미지 파일을 읽어와서 벡터에 넣어놓기, 폴더이미지의 크기와 갯수는 정해져 있으니 동적할당이 아니여도 됨, 95개, 전부 96x96픽셀
//..근데이거 같은 너비가 아니던데?

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <iostream>
#include <optional>
#include <string>
#include <vector>
#include <cstdlib>//정수절대값 구하기
using namespace std;

vector<vector<unsigned char>> scanImg2D(string filePass);

// 버킷 0, 1, 2, 3에 대응하는 근사 가로 너비(px, 96pt 기준 임시값)
const int BUCKET_WIDTH[4] = {24, 42, 64, 88};

class AsciiGlyph {
protected:
    char ch_;
    int ascii_;
    int width_bucket_;

public:
    vector<vector<unsigned char>> img;

    AsciiGlyph(char ch, int width_bucket)//버킷+ch+아스키
        : ch_(ch), ascii_(static_cast<unsigned char>(ch)), width_bucket_(width_bucket) {}

    //겟함수
    char ch() const{ return ch_; }
    int ascii() const{ return ascii_; }
    int width_bucket() const{ return width_bucket_; }
    const vector<vector<unsigned char>>& getImg() const { return img; }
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
vector<vector<unsigned char>> scanImg2D(string filePass= "butterfly_50jpg.jpg") {
    int width=96, height=96, channels=3;//가로 세로, 픽셀당 채널?컴포넌트 갯수? 설정된건 기본값일 뿐임

    // 1. 이미지 파일 로드 (JPEG, PNG, TGA, BMP 등의 이미지 포맷)
    //각 픽셀의 256 컬러 RGB 값들이 저장되는 배열
    // req_desired_channels가 0이면 원본 채널 유지 (RGB는 3, RGBA는 4)
    // 결로중 한국어가 있으면 실패할수 있음...
    unsigned char* imgDa = stbi_load(filePass.c_str(), &width, &height, &channels, 0);//""안에 이미지
    cout << filePass.c_str() << " 로드중... " << endl;
    if( imgDa=NULL){
        cout << "파일을 찾을 수 없습니다." <<endl;
        stbi_image_free(imgDa);
        exit(1);
    }

    // 2. 벡터 배열화
    //size_t 란게 배열인덱스 표현하기 좋다더라.
    //unsigned char 0 ~ 255 1바이트의 자료형
    size_t total_bytes = static_cast<size_t>(width) * height * channels;
    vector<unsigned char> pixel_array(imgDa, imgDa + total_bytes);

    // 3차원 벡터(컬러),2차원백터(흑백)
    vector<vector<vector<unsigned char>>> img3Da(height, vector<vector<unsigned char>>(width, vector<unsigned char>(channels)));
    vector<vector<unsigned char>> img2Da(height, vector<unsigned char>(width));
    // 3차원 벡터화
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            for (int z = 0; z < channels; ++z) {
                size_t idx = (static_cast<size_t>(y) * width + x) * channels + z;
                img3Da[y][x][z] = imgDa[idx];
            }
        }
    }

    //흑백
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            size_t idx = (static_cast<size_t>(y) * width + x) * channels;
            img2Da[y][x] = (img3Da[y][x][0] + img3Da[y][x][1] + img3Da[y][x][2]) / 3;
        }
    }


    // 3. imgDa가 할당한 메모리 해제
    stbi_image_free(imgDa);

    return img2Da;
}

//세로크기 n~2n사이즈로 압축, 그 벡터 자체를 줄임
void imgReduction(vector<vector<unsigned char>> & img2Da,int Size){
    int width=img2Da[0].size(), height=img2Da.size();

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
    for (auto& row : img2Da) {
        row.resize(width); 
    }
}

//1/0변환. 한칸 주변 4칸과 자기칸을 비교해서 생성, 테두리는 계산x
vector<vector<unsigned char>> makeImg1D(vector<vector<unsigned char>> & img2Da){
    vector<vector<unsigned char>> img1Da;
    int width=img2Da[0].size(), height=img2Da.size();
    long long int goal;

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            goal += img2Da[y][x];
        }
    }
    goal /= height*width; //goal은 모든 화소의 평균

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

    return img1Da;
}

void oneToOne(const vector<vector<unsigned char>> & wantToTrans,const vector<AsciiGlyph> & all){
    int width = wantToTrans[0].size(), height=wantToTrans.size();
    long long int revereScore;
    long long int RSbest=0;
    int Bidx=0;
    bool newB = true;

    for (int y = 0; y < height; y+96) {
        for (int x = 0; x < width;) {

            //스페이스, 맨 앞자리는 따로 
            //constexpr int BUCKET_WIDTH[4] = {24, 42, 64, 88};
            for (int i = 0; i < 96; ++i) {
                    for (int j = 0+BUCKET_WIDTH[all[0].width_bucket()]/2; j < 96-BUCKET_WIDTH[all[0].width_bucket()]/2; ++j) {
                        revereScore += (wantToTrans[y+i][x+j] + all[0].img[i][j])*(wantToTrans[y+i][x+j] + all[0].img[i][j])/BUCKET_WIDTH[4];
                    }
                }
            RSbest=revereScore;

            for (int k = 1; k < 95; ++k) {//글자 94개 반복문
                revereScore=0;
                newB=true;
                for (int i = 0; i < 96; ++i) {
                    for (int j = 0+BUCKET_WIDTH[all[k].width_bucket()]/2; j < 96-BUCKET_WIDTH[all[k].width_bucket()]/2; ++j) {
                        revereScore += (wantToTrans[y+i][x+j] + all[k].img[i][j])*(wantToTrans[y+i][x+j] + all[k].img[i][j])/BUCKET_WIDTH[4];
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

            x+=BUCKET_WIDTH[all[Bidx].width_bucket()];
            cout << all[Bidx].ch();

        }
        cout << endl;
    }
    cout << ".....출력종료" << endl;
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
    vector<vector<unsigned char>> wantToTrans = scanImg2D("butterfly_50jpg.jpg");
    //imgReduction(wantToTrans,1000);

    oneToOne(wantToTrans,table.all());
    return 0;
} 