#include "Hospital.h"
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
using namespace std;
namespace {
struct InputClosed {};
string line(const string& prompt){cout<<prompt;string value;if(!getline(cin,value))throw InputClosed{};return value;}
int number(const string& prompt,int low=0,int high=1000000){for(;;){string text=line(prompt);try{size_t used=0;int value=stoi(text,&used);if(used==text.size()&&value>=low&&value<=high)return value;}catch(...){}cout<<"Enter a whole number from "<<low<<" to "<<high<<".\n";}}
bool safeField(const string& value,size_t limit=120){return !value.empty()&&value.size()<=limit&&value.find_first_of(",\r\n")==string::npos;}
bool validDate(const string& value){if(value.size()!=10||value[4]!='-'||value[7]!='-')return false;for(size_t i=0;i<value.size();++i)if(i!=4&&i!=7&&!isdigit(static_cast<unsigned char>(value[i])))return false;int y=stoi(value.substr(0,4)),m=stoi(value.substr(5,2)),d=stoi(value.substr(8,2));if(y<1900||m<1||m>12)return false;const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};int maximum=days[m-1];if(m==2&&(y%4==0&&(y%100!=0||y%400==0)))maximum=29;return d>=1&&d<=maximum;}
bool positiveInteger(const string& text,int& value){if(text.empty())return false;for(char c:text)if(!isdigit(static_cast<unsigned char>(c)))return false;try{size_t used=0;value=stoi(text,&used);return used==text.size()&&value>0;}catch(...){return false;}}
bool beginCsvWrite(const string& name,ofstream& out){string temp=name+".tmp";out.open(temp,ios::trunc);if(!out){cerr<<"Cannot write "<<temp<<"; existing data was left unchanged.\n";return false;}return true;}
bool finishCsvWrite(const string& name,ofstream& out){string temp=name+".tmp";out.flush();if(!out){out.close();error_code ec;filesystem::remove(temp,ec);cerr<<"Write failed for "<<name<<"; existing data was left unchanged.\n";return false;}out.close();
#ifdef _WIN32
if(!MoveFileExW(filesystem::path(temp).c_str(),filesystem::path(name).c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){error_code ec;filesystem::remove(temp,ec);cerr<<"Cannot replace "<<name<<"; existing data was left unchanged.\n";return false;}
#else
error_code ec;filesystem::rename(temp,name,ec);if(ec){filesystem::remove(temp,ec);cerr<<"Cannot replace "<<name<<"; existing data was left unchanged.\n";return false;}
#endif
return true;}
bool openCsvRead(const string& name,bool& writable,ifstream& input){input.open(name);if(input)return true;error_code ec;if(filesystem::exists(name,ec)||ec){writable=false;cerr<<"Cannot read "<<name<<"; the file will not be overwritten.\n";}return false;}
bool nextCsvRow(ifstream& input,const string& name,bool& writable,int& lineNumber,string& row){while(getline(input,row)){++lineNumber;if(!row.empty()&&row.back()=='\r')row.pop_back();if(!row.empty())return true;}if(input.bad()){writable=false;cerr<<"Read error in "<<name<<"; original file will be preserved.\n";}return false;}
string lower(string value){for(char& c:value)c=static_cast<char>(tolower(static_cast<unsigned char>(c)));return value;}
int nodeHeight(PatientIdNode* node){return node?node->height:0;}
void updateHeight(PatientIdNode* node){node->height=1+max(nodeHeight(node->left),nodeHeight(node->right));}
PatientIdNode* makeNode(int id){PatientIdNode* node=new PatientIdNode(id);node->height=1;node->left=node->right=nullptr;return node;}
PatientIdNode* rotateRight(PatientIdNode* top){PatientIdNode* left=top->left;top->left=left->right;left->right=top;updateHeight(top);updateHeight(left);return left;}
PatientIdNode* rotateLeft(PatientIdNode* top){PatientIdNode* right=top->right;top->right=right->left;right->left=top;updateHeight(top);updateHeight(right);return right;}
void deleteTree(PatientIdNode* node){if(!node)return;deleteTree(node->left);deleteTree(node->right);delete node;}
void displayHistoryReverse(HistoryNode* node,int patientId){if(!node)return;displayHistoryReverse(node->next,patientId);if(node->patientId==patientId)cout<<node->date<<" | "<<node->note<<'\n';}
}
Hospital::Hospital():patientBst(nullptr),patientAvl(nullptr),appointmentHead(nullptr),appointmentTail(nullptr),currentAppointment(nullptr),undoTop(0),patientsWritable(true),doctorsWritable(true),appointmentsWritable(true),historyWritable(true){}
Hospital::~Hospital(){clearHistory();clearPatientTrees();while(appointmentHead){AppointmentNode* next=appointmentHead->next;delete appointmentHead;appointmentHead=next;}}
void Hospital::clearPatientTrees(){deleteTree(patientBst);deleteTree(patientAvl);patientBst=patientAvl=nullptr;}
void Hospital::clearHistory(){while(historyHead){HistoryNode* next=historyHead->next;delete historyHead;historyHead=next;}}
PatientIdNode* Hospital::bstInsert(PatientIdNode* node,int id){if(!node)return makeNode(id);if(id<node->id)node->left=bstInsert(node->left,id);else if(id>node->id)node->right=bstInsert(node->right,id);return node;}
bool Hospital::bstContains(PatientIdNode* node,int id){while(node){if(id==node->id)return true;node=id<node->id?node->left:node->right;}return false;}
PatientIdNode* Hospital::avlInsert(PatientIdNode* node,int id){if(!node)return makeNode(id);if(id<node->id)node->left=avlInsert(node->left,id);else if(id>node->id)node->right=avlInsert(node->right,id);else return node;updateHeight(node);int balance=nodeHeight(node->left)-nodeHeight(node->right);if(balance>1&&id<node->left->id)return rotateRight(node);if(balance< -1&&id>node->right->id)return rotateLeft(node);if(balance>1&&id>node->left->id){node->left=rotateLeft(node->left);return rotateRight(node);}if(balance< -1&&id<node->right->id){node->right=rotateRight(node->right);return rotateLeft(node);}return node;}
bool Hospital::avlContains(PatientIdNode* node,int id){while(node){if(id==node->id)return true;node=id<node->id?node->left:node->right;}return false;}
void Hospital::rebuildIndexes(){patientHash.clear();clearPatientTrees();for(size_t i=0;i<patientCount;++i){int id=patients[i].getId();patientHash.insert(id,static_cast<int>(i));patientBst=bstInsert(patientBst,id);patientAvl=avlInsert(patientAvl,id);size_t j=i;while(j>0&&patientIdsSorted[j-1]>id){patientIdsSorted[j]=patientIdsSorted[j-1];--j;}patientIdsSorted[j]=id;}}
int Hospital::nextPatientId()const{int largest=0;for(size_t i=0;i<patientCount;++i)largest=max(largest,patients[i].getId());return largest==numeric_limits<int>::max()?0:largest+1;}
int Hospital::nextDoctorId()const{int largest=0;for(size_t i=0;i<doctorCount;++i)largest=max(largest,doctors[i].getId());return largest==numeric_limits<int>::max()?0:largest+1;}
int Hospital::nextAppointmentId()const{int largest=0;for(size_t i=0;i<appointmentCount;++i)largest=max(largest,appointments[i].getId());return largest==numeric_limits<int>::max()?0:largest+1;}
bool Hospital::pushUndo(char type,int id){if(undoTop==1000){cout<<"Undo stack is full; this operation cannot be undone.\n";return false;}undoLog[undoTop++]={type,id};return true;}
bool Hospital::binarySearchPatientId(int id)const{int left=0,right=static_cast<int>(patientCount)-1;while(left<=right){int middle=left+(right-left)/2;if(patientIdsSorted[middle]==id)return true;if(patientIdsSorted[middle]<id)left=middle+1;else right=middle-1;}return false;}
bool Hospital::doctorExists(int id)const{for(size_t i=0;i<doctorCount;++i)if(doctors[i].getId()==id)return true;return false;}
void Hospital::rebuildAppointmentList(){while(appointmentHead){AppointmentNode* next=appointmentHead->next;delete appointmentHead;appointmentHead=next;}appointmentHead=appointmentTail=currentAppointment=nullptr;for(size_t i=0;i<appointmentCount;++i){AppointmentNode* node=new AppointmentNode(appointments[i]);node->prev=appointmentTail;node->next=nullptr;if(appointmentTail)appointmentTail->next=node;else appointmentHead=node;appointmentTail=node;}currentAppointment=appointmentHead;}
void Hospital::loadData(){
    error_code ec;filesystem::create_directories(dataDir,ec);if(ec){cerr<<"Cannot access data directory: "<<ec.message()<<". Records will not be saved.\n";patientsWritable=doctorsWritable=appointmentsWritable=historyWritable=false;return;}
    string path=dataDir+"patients.csv",row;ifstream input;int lineNumber=0;
    if(openCsvRead(path,patientsWritable,input))while(nextCsvRow(input,path,patientsWritable,lineNumber,row)){Patient item=Patient::fromCSV(row);bool valid=item.getId()>0&&patientCount<500;for(size_t i=0;i<patientCount;++i)if(patients[i].getId()==item.getId())valid=false;if(valid)patients[patientCount++]=item;else{patientsWritable=false;cerr<<"Invalid or duplicate row in "<<path<<" at line "<<lineNumber<<"; original file will be preserved.\n";}}
    path=dataDir+"doctors.csv";input.close();input.clear();lineNumber=0;
    if(openCsvRead(path,doctorsWritable,input))while(nextCsvRow(input,path,doctorsWritable,lineNumber,row)){Doctor item=Doctor::fromCSV(row);bool valid=item.getId()>0&&doctorCount<200;for(size_t i=0;i<doctorCount;++i)if(doctors[i].getId()==item.getId())valid=false;if(valid){doctors[doctorCount++]=item;dutyDoctors.insert(item.getId());}else{doctorsWritable=false;cerr<<"Invalid or duplicate row in "<<path<<" at line "<<lineNumber<<"; original file will be preserved.\n";}}
    rebuildIndexes();
    path=dataDir+"appointments.csv";input.close();input.clear();lineNumber=0;
    if(openCsvRead(path,appointmentsWritable,input))while(nextCsvRow(input,path,appointmentsWritable,lineNumber,row)){Appointment item=Appointment::fromCSV(row);bool valid=item.getId()>0&&appointmentCount<1000&&patientHash.find(item.getPatientId())>=0&&doctorExists(item.getDoctorId());for(size_t i=0;i<appointmentCount;++i)if(appointments[i].getId()==item.getId())valid=false;if(valid)appointments[appointmentCount++]=item;else{appointmentsWritable=false;cerr<<"Invalid or duplicate row in "<<path<<" at line "<<lineNumber<<"; original file will be preserved.\n";}}
    path=dataDir+"history.csv";input.close();input.clear();lineNumber=0;
    if(openCsvRead(path,historyWritable,input))while(nextCsvRow(input,path,historyWritable,lineNumber,row)){size_t first=row.find(','),second=first==string::npos?first:row.find(',',first+1);int id=0;bool valid=second!=string::npos&&row.find(',',second+1)==string::npos&&positiveInteger(row.substr(0,first),id)&&patientHash.find(id)>=0;string date,note;if(valid){date=row.substr(first+1,second-first-1);note=row.substr(second+1);valid=validDate(date)&&safeField(note);}if(valid){HistoryNode* node=new HistoryNode(date,note);node->patientId=id;node->next=historyHead;historyHead=node;}else{historyWritable=false;cerr<<"Invalid or duplicate row in "<<path<<" at line "<<lineNumber<<"; original file will be preserved.\n";}}
    rebuildAppointmentList();
}
void Hospital::savePatients()const{if(!patientsWritable){cerr<<"Patients were not saved because the existing CSV contains invalid or duplicate rows.\n";return;}ofstream out;if(!beginCsvWrite(dataDir+"patients.csv",out))return;for(size_t i=0;i<patientCount;++i)out<<patients[i].toCSV()<<'\n';finishCsvWrite(dataDir+"patients.csv",out);}
void Hospital::saveDoctors()const{if(!doctorsWritable){cerr<<"Doctors were not saved because the existing CSV contains invalid or duplicate rows.\n";return;}ofstream out;if(!beginCsvWrite(dataDir+"doctors.csv",out))return;for(size_t i=0;i<doctorCount;++i)out<<doctors[i].toCSV()<<'\n';finishCsvWrite(dataDir+"doctors.csv",out);}
void Hospital::saveAppointments()const{if(!appointmentsWritable){cerr<<"Appointments were not saved because the existing CSV contains invalid or duplicate rows.\n";return;}ofstream out;if(!beginCsvWrite(dataDir+"appointments.csv",out))return;for(size_t i=0;i<appointmentCount;++i)out<<appointments[i].toCSV()<<'\n';finishCsvWrite(dataDir+"appointments.csv",out);}
void Hospital::saveHistory()const{if(!historyWritable){cerr<<"Medical history was not saved because the existing CSV contains invalid rows.\n";return;}ofstream out;if(!beginCsvWrite(dataDir+"history.csv",out))return;for(HistoryNode* node=historyHead;node;node=node->next)out<<node->patientId<<','<<node->date<<','<<node->note<<'\n';finishCsvWrite(dataDir+"history.csv",out);}
bool Hospital::login(){cout<<"\n=== HOSPITAL MANAGEMENT SYSTEM ===\nLocal account: admin / admin123\n";for(int attempt=0;attempt<3;++attempt){string user=line("Username: "),password=line("Password: ");if(user=="admin"&&password=="admin123")return true;cout<<"Invalid credentials. Attempts left: "<<2-attempt<<'\n';}return false;}
void Hospital::run(){try{if(!login()){cout<<"Login failed. Goodbye.\n";return;}loadData();dashboard();}catch(const InputClosed&){cout<<"Input closed. Exiting safely.\n";}catch(const exception& error){cerr<<"Application error: "<<error.what()<<'\n';}}
void Hospital::dashboard(){for(;;){cout<<"\n=== HOSPITAL DASHBOARD ===\n1 Patients  2 Doctors  3 Appointments  4 Medical history\n5 Emergency triage  6 Departments and routes  7 Undo latest add  8 Recent changes  0 Exit\n";switch(number("Choice: ",0,8)){case 1:patientMenu();break;case 2:doctorMenu();break;case 3:appointmentMenu();break;case 4:historyMenu();break;case 5:emergencyMenu();break;case 6:departmentMenu();break;case 7:undoLast();break;case 8:viewUndoHistory();break;case 0:savePatients();saveDoctors();saveAppointments();cout<<"Saved. Goodbye.\n";return;}}}
void Hospital::searchPatient(){string query=line("ID or name: ");if(query.empty()||query.size()>120){cout<<"Enter a search value of 1-120 characters.\n";return;}int id=0;try{size_t used=0;id=stoi(query,&used);if(used!=query.size())id=0;}catch(...){}if(id>0){int index=patientHash.find(id);if(index>=0){Patient& item=patients[index];cout<<"Patient "<<item.getId()<<" | "<<item.getName()<<" | "<<item.getDisease()<<'\n';cout<<"BST: "<<(bstContains(patientBst,id)?"found":"not found")<<"; AVL: "<<(avlContains(patientAvl,id)?"found":"not found")<<"; hash index: found; binary search: "<<(binarySearchPatientId(id)?"found":"not found")<<'\n';}else cout<<"Patient not found (BST "<<(bstContains(patientBst,id)?"found":"not found")<<", AVL "<<(avlContains(patientAvl,id)?"found":"not found")<<", hash not found, binary search "<<(binarySearchPatientId(id)?"found":"not found")<<").\n";return;}bool found=false;for(size_t i=0;i<patientCount;++i)if(lower(patients[i].getName()).find(lower(query))!=string::npos){cout<<patients[i].getId()<<" | "<<patients[i].getName()<<'\n';found=true;}if(!found)cout<<"No matching patient.\n";}
void Hospital::sortPatients(){
    cout<<"1 Bubble, 2 Selection, 3 Insertion, 4 Merge: ";int algorithm=number("",1,4);
    if(algorithm==1){for(size_t pass=0;pass<patientCount;++pass)for(size_t i=1;i<patientCount-pass;++i)if(lower(patients[i-1].getName())>lower(patients[i].getName()))swap(patients[i-1],patients[i]);}
    else if(algorithm==2){for(size_t i=0;i<patientCount;++i){size_t smallest=i;for(size_t j=i+1;j<patientCount;++j)if(lower(patients[j].getName())<lower(patients[smallest].getName()))smallest=j;swap(patients[i],patients[smallest]);}}
    else if(algorithm==3){for(size_t i=1;i<patientCount;++i){Patient value=patients[i];size_t j=i;while(j>0&&lower(patients[j-1].getName())>lower(value.getName())){patients[j]=patients[j-1];--j;}patients[j]=value;}}
    else {Patient temporary[500];sortMerge(0,patientCount,temporary);}
    rebuildIndexes();savePatients();cout<<"Sorted using selected algorithm.\n";
}
void Hospital::patientMenu(){
    for(;;){
        cout<<"\n--- PATIENTS ---\n1 Add  2 View  3 Search by ID/name  4 Update  5 Delete  6 Sort records  7 Insert at position  0 Back\n";
        int choice=number("Choice: ",0,7);if(!choice)return;
        if(choice==1){
            if(patientCount==500){cout<<"Patient list is full.\n";continue;}
            int id=nextPatientId();if(!id){cout<<"Patient ID space is exhausted.\n";continue;}
            int age=number("Age: ",0,130);string name=line("Name (no commas): "),condition=line("Condition: "),phone=line("Phone: ");
            if(!safeField(name)||!safeField(condition)||!safeField(phone)){cout<<"Text fields must be 1-120 characters and cannot contain commas.\n";continue;}
            patients[patientCount++]=Patient(id,name,age,condition,phone);rebuildIndexes();savePatients();pushUndo('P',id);cout<<"Added patient ID "<<id<<".\n";
        }else if(choice==2){for(size_t i=0;i<patientCount;++i)cout<<patients[i].getId()<<" | "<<patients[i].getName()<<" | age "<<patients[i].getAge()<<" | "<<patients[i].getDisease()<<'\n';if(!patientCount)cout<<"No patients.\n";}
        else if(choice==3)searchPatient();
        else if(choice==4||choice==5){
            int id=number("Patient ID: ",1),index=patientHash.find(id);if(index<0){cout<<"Patient not found.\n";continue;}
            if(choice==4){string name=line("New name: "),condition=line("New condition: "),phone=line("New phone: ");if(!safeField(name)||!safeField(condition)||!safeField(phone)){cout<<"Text fields must be 1-120 characters and cannot contain commas.\n";continue;}patients[index]=Patient(id,name,number("New age: ",0,130),condition,phone);savePatients();cout<<"Patient updated.\n";}
            else{bool linked=false;for(size_t i=0;i<appointmentCount;++i)linked|=appointments[i].getPatientId()==id;for(HistoryNode* node=historyHead;node;node=node->next)linked|=node->patientId==id;if(linked){cout<<"Patient has linked appointments or medical history and cannot be deleted.\n";continue;}for(size_t i=index;i+1<patientCount;++i)patients[i]=patients[i+1];--patientCount;rebuildIndexes();savePatients();cout<<"Patient deleted.\n";}
        }else if(choice==6)sortPatients();
        else{
            if(patientCount==500){cout<<"Patient list is full.\n";continue;}
            int id=nextPatientId();if(!id){cout<<"Patient ID space is exhausted.\n";continue;}
            cout<<"1 At beginning  2 At end  3 Before patient ID  4 After patient ID\n";
            int positionChoice=number("Insertion position: ",1,4);size_t position=patientCount;
            if(positionChoice==1)position=0;
            else if(positionChoice==3||positionChoice==4){int target=number("Reference patient ID: ",1),index=patientHash.find(target);if(index<0){cout<<"Patient not found.\n";continue;}position=static_cast<size_t>(index)+(positionChoice==4?1:0);}
            int age=number("Age: ",0,130);string name=line("Name (no commas): "),condition=line("Condition: "),phone=line("Phone: ");
            if(!safeField(name)||!safeField(condition)||!safeField(phone)){cout<<"Text fields must be 1-120 characters and cannot contain commas.\n";continue;}
            for(size_t i=patientCount;i>position;--i)patients[i]=patients[i-1];
            patients[position]=Patient(id,name,age,condition,phone);++patientCount;rebuildIndexes();savePatients();pushUndo('P',id);cout<<"Patient inserted at position. ID "<<id<<".\n";
        }
    }
}
void Hospital::doctorMenu(){
    for(;;){
        cout<<"\n--- DOCTORS ---\n1 Add  2 View  3 Search  4 Update  5 Delete  6 Next on duty  0 Back\n";
        int choice=number("Choice: ",0,6);if(!choice)return;
        if(choice==1){if(doctorCount==200){cout<<"Doctor list is full.\n";continue;}int id=nextDoctorId();if(!id){cout<<"Doctor ID space is exhausted.\n";continue;}string name=line("Name: "),specialty=line("Specialization: ");if(!safeField(name)||!safeField(specialty)){cout<<"Text fields must be 1-120 characters and cannot contain commas.\n";continue;}doctors[doctorCount++]=Doctor(id,name,number("Age: ",20,100),specialty);dutyDoctors.insert(id);saveDoctors();pushUndo('D',id);cout<<"Doctor added.\n";}
        else if(choice==2){for(size_t i=0;i<doctorCount;++i)cout<<doctors[i].getId()<<" | Dr. "<<doctors[i].getName()<<" | "<<doctors[i].getSpecialization()<<'\n';if(!doctorCount)cout<<"No doctors.\n";}
        else if(choice==3){string query=lower(line("Name or specialization: "));if(query.empty()||query.size()>120){cout<<"Enter a search value of 1-120 characters.\n";continue;}bool found=false;for(size_t i=0;i<doctorCount;++i)if(lower(doctors[i].getName()).find(query)!=string::npos||lower(doctors[i].getSpecialization()).find(query)!=string::npos){cout<<doctors[i].getId()<<" | "<<doctors[i].getName()<<'\n';found=true;}if(!found)cout<<"No match.\n";}
        else if(choice==4||choice==5){int id=number("Doctor ID: ",1);size_t index=0;while(index<doctorCount&&doctors[index].getId()!=id)++index;if(index==doctorCount){cout<<"Doctor not found.\n";continue;}if(choice==4){string name=line("Name: "),specialty=line("Specialization: ");if(!safeField(name)||!safeField(specialty)){cout<<"Text fields must be 1-120 characters and cannot contain commas.\n";continue;}doctors[index]=Doctor(id,name,number("Age: ",20,100),specialty);saveDoctors();cout<<"Doctor updated.\n";}else{bool linked=false;for(size_t i=0;i<appointmentCount;++i)linked|=appointments[i].getDoctorId()==id;if(linked){cout<<"Doctor has linked appointments and cannot be deleted.\n";continue;}for(size_t i=index;i+1<doctorCount;++i)doctors[i]=doctors[i+1];--doctorCount;dutyDoctors.erase(id);saveDoctors();cout<<"Doctor deleted.\n";}}
        else{int onDuty=0;if(!dutyDoctors.next(onDuty))cout<<"No doctor duty schedule is available.\n";else cout<<"On duty: Dr. "<<onDuty<<" (ID "<<onDuty<<").\n";}
    }
}
void Hospital::appointmentMenu(){
    for(;;){
        cout<<"\n--- APPOINTMENTS ---\n1 Book  2 View  3 Next appointment  4 Previous appointment  5 Add to waiting queue  6 Serve next  7 Delete appointment  8 View waiting list  0 Back\n";
        int choice=number("Choice: ",0,8);if(!choice)return;
        if(choice==1){if(appointmentCount==1000){cout<<"Appointment list is full.\n";continue;}int patientId=number("Patient ID: ",1),doctorId=number("Doctor ID: ",1);if(patientHash.find(patientId)<0){cout<<"Patient not found.\n";continue;}if(!doctorExists(doctorId)){cout<<"Doctor not found.\n";continue;}string date=line("Date (YYYY-MM-DD): "),reason=line("Reason: ");if(!validDate(date)||!safeField(reason)){cout<<"Use a real date in YYYY-MM-DD format and a reason of 1-120 characters without commas.\n";continue;}int id=nextAppointmentId();if(!id){cout<<"Appointment ID space is exhausted.\n";continue;}appointments[appointmentCount++]=Appointment(id,patientId,doctorId,date,reason);saveAppointments();rebuildAppointmentList();pushUndo('A',id);cout<<"Appointment booked.\n";}
        else if(choice==2){currentAppointment=appointmentHead;if(!currentAppointment)cout<<"No appointments.\n";while(currentAppointment){cout<<currentAppointment->value.toCSV()<<'\n';currentAppointment=currentAppointment->next;}}
        else if(choice==3||choice==4){if(!currentAppointment)currentAppointment=choice==3?appointmentHead:appointmentTail;else currentAppointment=choice==3?(currentAppointment->next?currentAppointment->next:appointmentHead):(currentAppointment->prev?currentAppointment->prev:appointmentTail);if(currentAppointment)cout<<currentAppointment->value.toCSV()<<'\n';else cout<<"No appointments.\n";}
        else if(choice==5){int id=number("Patient ID: ",1);if(patientHash.find(id)<0)cout<<"Patient not found.\n";else if(!waitingQueue.enqueue(id))cout<<"Waiting queue is full.\n";else cout<<"Added to FIFO waiting queue.\n";}
        else if(choice==6){int id=0;if(!waitingQueue.dequeue(id))cout<<"Queue empty.\n";else cout<<"Serving patient "<<id<<".\n";}
        else if(choice==7){int id=number("Appointment ID: ",1);size_t index=0;while(index<appointmentCount&&appointments[index].getId()!=id)++index;if(index==appointmentCount){cout<<"Appointment not found.\n";continue;}for(size_t i=index;i+1<appointmentCount;++i)appointments[i]=appointments[i+1];--appointmentCount;saveAppointments();rebuildAppointmentList();cout<<"Appointment deleted.\n";}
        else{if(waitingQueue.empty())cout<<"Queue empty.\n";else{cout<<"Waiting patients: ";int id=0;for(int i=0;i<waitingQueue.size();++i)if(waitingQueue.at(i,id))cout<<id<<(i+1==waitingQueue.size()?"\n":" -> ");}}
    }
}
void Hospital::historyMenu(){
    for(;;){cout<<"\n--- MEDICAL HISTORY ---\n1 Add note at beginning  2 View history  3 Delete first  4 Delete last  5 Delete by date  6 View in reverse  7 Add note at end  0 Back\n";int choice=number("Choice: ",0,7);if(!choice)return;int id=number("Patient ID: ",1);if(patientHash.find(id)<0){cout<<"Patient not found.\n";continue;}
        if(choice==1||choice==7){string date=line("Date (YYYY-MM-DD): "),note=line("Visit note: ");if(!validDate(date)||!safeField(note)){cout<<"Use a real date in YYYY-MM-DD format and a note of 1-120 characters without commas.\n";continue;}HistoryNode* item=new HistoryNode(date,note);item->patientId=id;if(choice==1||!historyHead) {item->next=historyHead;historyHead=item;}else{HistoryNode* tail=historyHead;while(tail->next)tail=tail->next;tail->next=item;item->next=nullptr;}saveHistory();}
        else if(choice==2){bool found=false;for(HistoryNode* item=historyHead;item;item=item->next)if(item->patientId==id){cout<<item->date<<" | "<<item->note<<'\n';found=true;}if(!found)cout<<"No history found.\n";}
        else if(choice==6){displayHistoryReverse(historyHead,id);}
        else{
            string requestedDate;if(choice==5){requestedDate=line("History date (YYYY-MM-DD): ");if(!validDate(requestedDate)){cout<<"Use a real date in YYYY-MM-DD format.\n";continue;}}
            HistoryNode* previous=nullptr;HistoryNode* node=historyHead;HistoryNode* selected=nullptr;HistoryNode* selectedPrevious=nullptr;
            while(node){if(node->patientId==id&&(choice!=5||node->date==requestedDate)){selected=node;selectedPrevious=previous;if(choice==3||choice==5)break;}previous=node;node=node->next;}
            if(!selected){cout<<"No matching history entry.\n";continue;}
            if(choice==4){while(node){if(node->patientId==id){selected=node;selectedPrevious=previous;}previous=node;node=node->next;}}
            if(selectedPrevious)selectedPrevious->next=selected->next;else historyHead=selected->next;delete selected;saveHistory();cout<<"History entry deleted.\n";
        }
    }
}
void Hospital::emergencyMenu(){
    for(;;){cout<<"\n--- EMERGENCY TRIAGE ---\n1 Register emergency  2 View highest priority  3 Treat next  4 View all priorities  0 Back\n";int choice=number("Choice: ",0,4);if(!choice)return;
        if(choice==1){int id=number("Patient ID: ",1),severity=number("Severity (1-5): ",1,5);if(patientHash.find(id)<0){cout<<"Patient not found.\n";continue;}string reason=line("Emergency reason: ");if(!safeField(reason)){cout<<"Reason must be 1-120 characters without commas.\n";continue;}EmergencyRecord item={id,severity,reason};if(!emergencies.insert(item))cout<<"Emergency queue is full.\n";else cout<<"Added to severity priority queue.\n";}
        else if(choice==4)emergencies.display();
        else{EmergencyRecord item;if(!emergencies.top(item)){cout<<"No emergency patients.\n";continue;}cout<<"Patient "<<item.patientId<<" severity "<<item.severity<<" | "<<item.reason<<'\n';if(choice==3)emergencies.remove(item);}
    }
}
void Hospital::undoLast(){
    if(!undoTop){cout<<"Nothing to undo.\n";return;}UndoRecord item=undoLog[undoTop-1];
    if(item.type=='P'){bool linked=false;for(size_t i=0;i<appointmentCount;++i)linked|=appointments[i].getPatientId()==item.id;for(HistoryNode* node=historyHead;node;node=node->next)linked|=node->patientId==item.id;if(linked){cout<<"Cannot undo patient addition because the patient has linked records.\n";return;}}
    if(item.type=='D')for(size_t i=0;i<appointmentCount;++i)if(appointments[i].getDoctorId()==item.id){cout<<"Cannot undo doctor addition because the doctor has linked appointments.\n";return;}
    --undoTop;
    if(item.type=='P'){int index=patientHash.find(item.id);if(index>=0){for(size_t i=index;i+1<patientCount;++i)patients[i]=patients[i+1];--patientCount;rebuildIndexes();}savePatients();}
    else if(item.type=='D'){size_t index=0;while(index<doctorCount&&doctors[index].getId()!=item.id)++index;if(index<doctorCount){for(size_t i=index;i+1<doctorCount;++i)doctors[i]=doctors[i+1];--doctorCount;dutyDoctors.erase(item.id);}saveDoctors();}
    else{size_t index=0;while(index<appointmentCount&&appointments[index].getId()!=item.id)++index;if(index<appointmentCount){for(size_t i=index;i+1<appointmentCount;++i)appointments[i]=appointments[i+1];--appointmentCount;rebuildAppointmentList();}saveAppointments();}
    cout<<"Undid most recent add operation.\n";
}
void Hospital::viewUndoHistory()const{
    if(!undoTop){cout<<"No recent additions.\n";return;}
    cout<<"Recent additions (latest first):\n";
    for(size_t index=undoTop;index>0;--index){const UndoRecord& item=undoLog[index-1];const char* type=item.type=='P'?"Patient":(item.type=='D'?"Doctor":"Appointment");cout<<type<<" ID "<<item.id<<'\n';}
}
void Hospital::departmentMenu(){
    const char* names[]={"Reception","Emergency","Cardiology","Surgery","Radiology","Pharmacy"};
    int graph[6][6]={{0,2,0,0,0,1},{2,0,3,5,2,0},{0,3,0,2,0,0},{0,5,2,0,3,0},{0,2,0,3,0,2},{1,0,0,0,2,0}};
    for(int i=0;i<6;++i) cout<<i<<" "<<names[i]<<'\n';
    int start=number("Start department: ",0,5);
    cout<<"Adjacency matrix:\n";for(int i=0;i<6;++i){for(int j=0;j<6;++j)cout<<graph[i][j]<<' ';cout<<'\n';}
    bool visited[6]={};int queue[6],front=0,rear=0;queue[rear++]=start;visited[start]=true;cout<<"BFS: ";
    while(front<rear){int node=queue[front++];cout<<names[node]<<" -> ";for(int next=0;next<6;++next)if(graph[node][next]&&!visited[next]){visited[next]=true;queue[rear++]=next;}}cout<<"end\n";
    for(int i=0;i<6;++i) visited[i]=false;
    int stack[6],top=0;stack[top++]=start;cout<<"DFS: ";
    visited[start]=true;
    while(top){int node=stack[--top];cout<<names[node]<<" -> ";for(int next=5;next>=0;--next)if(graph[node][next]&&!visited[next]){visited[next]=true;stack[top++]=next;}}cout<<"end\n";
    int destination=number("Route destination: ",0,5),distance[6],parent[6];bool used[6]={};const int infinity=100000;for(int i=0;i<6;++i){distance[i]=infinity;parent[i]=-1;}distance[start]=0;
    for(int step=0;step<6;++step){int node=-1;for(int i=0;i<6;++i)if(!used[i]&&(node<0||distance[i]<distance[node]))node=i;if(node<0||distance[node]==infinity)break;used[node]=true;for(int next=0;next<6;++next)if(graph[node][next]&&distance[next]>distance[node]+graph[node][next]){distance[next]=distance[node]+graph[node][next];parent[next]=node;}}
    if(distance[destination]==infinity)cout<<"No route to destination.\n";else{cout<<"Shortest route distance: "<<distance[destination]<<"\nRoute: ";int path[6],length=0;for(int node=destination;node>=0;node=parent[node])path[length++]=node;for(int i=length-1;i>=0;--i)cout<<names[path[i]]<<(i?" -> ":"\n");}
    bool inTree[6]={};int best[6],bestParent[6];for(int i=0;i<6;++i){best[i]=infinity;bestParent[i]=-1;}best[0]=0;int total=0,edgeCount=0;cout<<"Prim selected edges:\n";
    for(int step=0;step<6;++step){int node=-1;for(int i=0;i<6;++i)if(!inTree[i]&&(node<0||best[i]<best[node]))node=i;if(node<0)break;if(best[node]==infinity){best[node]=0;cout<<"  disconnected component begins at "<<names[node]<<'\n';}else if(bestParent[node]>=0){total+=best[node];++edgeCount;cout<<"  "<<names[bestParent[node]]<<" - "<<names[node]<<" : "<<best[node]<<'\n';}inTree[node]=true;for(int next=0;next<6;++next)if(graph[node][next]&&!inTree[next]&&graph[node][next]<best[next]){best[next]=graph[node][next];bestParent[next]=node;}}
    cout<<"Prim total weight: "<<total<<" across "<<edgeCount<<" edges\n";
}
void Hospital::sortMerge(size_t first,size_t last,Patient temporary[]){
    if(last-first<2)return;
    size_t middle=first+(last-first)/2;
    sortMerge(first,middle,temporary);sortMerge(middle,last,temporary);
    size_t left=first,right=middle,out=first;while(left<middle&&right<last){if(lower(patients[left].getName())<=lower(patients[right].getName()))temporary[out++]=patients[left++];else temporary[out++]=patients[right++];}
    while(left<middle)temporary[out++]=patients[left++];
    while(right<last)temporary[out++]=patients[right++];
    for(size_t i=first;i<last;++i)patients[i]=temporary[i];
}
