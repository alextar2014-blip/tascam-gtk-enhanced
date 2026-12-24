#include "Interface.h"
/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/* 
 * File:   ODspLayout.cpp
 * Author: onkel
 * 
 * Created on January 16, 2017, 10:40 AM
 */

#include <iostream>

#include "config.h"

#include <gtkmm.h>
#ifdef HAVE_XML3
#include <libxml++/libxml++.h>
#include <libxml++/parsers/textreader.h>
#else
#include <libxml++-2.6/libxml++/libxml++.h>
#include <libxml++-2.6/libxml++/parsers/textreader.h>
#endif
#include "ODspLayout.h"
#include "OMainWnd.h"

#include <algorithm>
#include <cmath>
extern const char *eq_low_freq_map[], *eq_high_freq_map[], *cp_ration_map[];
static double hz(int i){
    const char* p=i<32?eq_low_freq_map[i]:eq_high_freq_map[i-32];
    return g_ascii_strtod(p,nullptr)*(strchr(p,'k')?1000.:1.);
}
// Schematic analog response of two shelves and two peak filters.
// The device does not expose its coefficient tables or a measured curve.
static double response(OMainWnd &w,int ch,double f){
    auto shelf=[](double x,double db){
        const double a=pow(10.,db/20.),p=pow(x,4.);
        return 10*log10((a+p)/(1/a+p));
    };
    auto bell=[](double x,double db,double q){
        const double a=pow(10.,db/20.),p=pow(q*(x-1./x),2.);
        return 10*log10((a+p)/(1/a+p));
    };
    return shelf(f/hz(w.m_low_freq_band[ch].get_value()),w.m_low_freq_gain[ch].get_value()-12)
      +shelf(hz(w.m_high_freq_band[ch].get_value()+32)/f,w.m_high_freq_gain[ch].get_value()-12)
      +bell(f/hz(w.m_mid_low_freq_band[ch].get_value()),w.m_mid_low_freq_gain[ch].get_value()-12,.25*(1<<w.m_mid_low_freq_width[ch].get_value()))
      +bell(f/hz(w.m_mid_high_freq_band[ch].get_value()),w.m_mid_high_freq_gain[ch].get_value()-12,.25*(1<<w.m_mid_high_freq_width[ch].get_value()));
}
static bool plot(Gtk::DrawingArea &a,const Cairo::RefPtr<Cairo::Context> &c,OMainWnd &w,int ch,bool eq){
    int W=std::lround(a.get_width()/ui::factor()),H=std::lround(a.get_height()/ui::factor()),L=43,T=33,X=W-L-23,Y=H-T-31;
    if(X<20 || Y<20) return true;
    const bool valid=ch>=0&&ch<16, enabled=valid&&(eq?w.m_eq_enable[ch].get_active():w.m_comp_enable[ch].get_active());
    auto text=[&](int x,int y,const std::string &v){
        c->move_to(x,y); c->show_text(v);
    };
    c->save();
    c->scale(ui::factor(),ui::factor());
    c->select_font_face("Sans",Cairo::FONT_SLANT_NORMAL,Cairo::FONT_WEIGHT_NORMAL);
    c->set_font_size(15);
    c->set_source_rgb(.81,.83,.85);
    if(valid) text(L,21,"Analog "+std::to_string(ch+1)+(enabled?"    ON":"    OFF"));
    else text(L,21,ui::tr("Select Analog 1–16","Выбери Analog 1–16"));
    c->set_source_rgb(.035,.035,.04);
    c->rectangle(L,T,X,Y); c->fill();
    c->set_line_width(1);
    for(int i=0;i<=4;i++){
        int y=T+Y*i/4;
        c->set_source_rgb(.65,.68,.72);
        text(5,y+5,std::to_string(eq?12-i*6:-i*12));
        c->set_source_rgb(.29,.30,.32); c->move_to(L,y+.5); c->line_to(L+X,y+.5); c->stroke();
    }
    for(int i=0;i<=6;i++){
        int x=L+X*i/6;
        c->set_source_rgb(.19,.21,.23);c->move_to(x+.5,T);c->line_to(x+.5,T+Y);c->stroke();
    }
    if(eq){
        for(auto f:{20,100,1000,10000,20000}){
            int x=L+int(X*log10(f/20.)/3.);
            c->set_source_rgb(.79,.81,.82);
            text(x-10,H-9,f<1000?std::to_string(f):std::to_string(f/1000)+"k");
        }
    }else{
        for(auto i:{0,1,2,3,4}){
            c->set_source_rgb(.79,.81,.82);text(L+X*i/4-12,H-9,std::to_string(12*i-48));
        }
    }
    if(valid){
        double t=w.m_threshold[ch].get_value()-32,g=w.m_gain[ch].get_value();
        int ri=w.m_ratio[ch].get_value();
        double slope=ri>=14?0.:1./g_ascii_strtod(cp_ration_map[ri],nullptr);
        c->rectangle(L,T,X,Y);c->clip();
        for(int i=0;i<=X;i++){
            double f=double(i)/X, in=-48.+48*f;
            double out=eq?response(w,ch,20*pow(1000.,f)):(in>t?t+(in-t)*slope:in)+g;
            double y=T+Y*(eq?.5-out/24.:-out/48.);
            if(i==0)c->move_to(L,y);else c->line_to(L+i,y);
        }
        c->set_source_rgb(.32,.88,1); c->set_line_width(2.4); c->stroke_preserve();
        double base=T+Y*(eq?.5:1.);
        c->line_to(L+X,base);c->line_to(L,base);c->close_path();c->set_source_rgba(.31,.86,1,enabled?.9:.38);c->fill();
    }
    c->restore(); return true;
}

ODspLayout::ODspLayout() : Gtk::VBox() {

	m_channel_type = MONO;
	set_halign(Gtk::ALIGN_FILL);
	add(m_grid);
	add(m_sep);
}

ODspLayout::ODspLayout(const ODspLayout& orig) {
}

ODspLayout::~ODspLayout() {
}

void ODspLayout::init(int index, OAlsa* alsa, Gtk::Window* wnd) {

	OMainWnd* wnd_ = (OMainWnd*) wnd;

	m_route = &wnd_->m_route;
    eqGraph.set_size_request(ui::px(385), ui::px(209)); cpGraph.set_size_request(ui::px(275), ui::px(209));
    eqGraph.set_hexpand(true); cpGraph.set_hexpand(true);
    eqGraph.set_tooltip_text(ui::tr("Approximate filter response based on the settings.","Приближённая АЧХ по настройкам полос."));
    cpGraph.set_tooltip_text(ui::tr("Static model, excluding attack and release.","Статическая характеристика без учёта атаки и восстановления."));
    eqGraph.signal_draw().connect([this,wnd_](const Cairo::RefPtr<Cairo::Context>& c){return plot(eqGraph,c,*wnd_,selection,true);});
    cpGraph.signal_draw().connect([this,wnd_](const Cairo::RefPtr<Cairo::Context>& c){return plot(cpGraph,c,*wnd_,selection,false);});
    for(int i=0;i<16;++i){
        auto refresh=[this,i](){if(i==selection){eqGraph.queue_draw();cpGraph.queue_draw();}};
        for(auto d:{&wnd_->m_low_freq_gain[i],&wnd_->m_low_freq_band[i],&wnd_->m_high_freq_gain[i],&wnd_->m_high_freq_band[i],&wnd_->m_mid_low_freq_gain[i],&wnd_->m_mid_low_freq_band[i],&wnd_->m_mid_low_freq_width[i],&wnd_->m_mid_high_freq_gain[i],&wnd_->m_mid_high_freq_band[i],&wnd_->m_mid_high_freq_width[i],&wnd_->m_ratio[i],&wnd_->m_gain[i],&wnd_->m_threshold[i]}) d->signal_value_changed.connect(refresh);
        wnd_->m_eq_enable[i].signal_toggled().connect(refresh);
        wnd_->m_comp_enable[i].signal_toggled().connect(refresh);
    }
	m_comp.init(index, alsa, wnd);
	m_eq.init(index, alsa, wnd);

}

void ODspLayout::set_channel_type(CHANNEL_TYPE num_channels) {
	m_channel_type = num_channels;
}

void ODspLayout::set_view_type(VIEW_TYPE view_type) {

	set_hexpand(true);
	set_halign(Gtk::ALIGN_FILL);
	m_grid.set_hexpand(true);
	m_grid.set_halign(Gtk::ALIGN_FILL);

	if (view_type == HIDDEN) {
		std::vector<Gtk::Widget*> childList = m_grid.get_children();
		std::vector<Gtk::Widget*>::iterator it;

		for (it = childList.begin(); it < childList.end(); it++) {
			m_grid.remove(**it);
		}
	}
	if (view_type == SINGLE_DSP) {
		auto eqLab=Gtk::manage(new Gtk::Label("EQUALIZER"));
        auto cpLab=Gtk::manage(new Gtk::Label("COMPRESSOR"));
        eqLab->set_name("section"); cpLab->set_name("section");
        eqLab->set_label(ui::tr("EQUALIZER   ·   APPROX. RESPONSE","ЭКВАЛАЙЗЕР   ·   РАСЧЁТНАЯ АЧХ"));
        cpLab->set_label(ui::tr("COMPRESSOR   ·   STATIC CURVE","КОМПРЕССОР   ·   СТАТИЧЕСКАЯ КРИВАЯ"));
        m_grid.attach(*eqLab,0,0,2,1);
        m_grid.attach(*cpLab,3,0,2,1);
        m_grid.attach(eqGraph,0,1,1,1);
        m_grid.attach(m_eq,1,1,1,1);
        m_grid.attach(m_eq_sep,2,0,1,2);
        m_grid.attach(cpGraph,3,1,1,1);
        m_grid.attach(m_comp,4,1,1,1);
        m_grid.attach(*m_route,5,0,1,2);
        m_grid.set_column_spacing(ui::px(13)); eqLab->show(); cpLab->show();
	}
	if(view_type == PREPARE) {
		m_grid.attach(m_eq, 0, 0, 1, 1);
		m_grid.attach(m_eq_sep, 1, 0, 1, 1);
		m_grid.attach(m_comp, 2, 0, 1, 1);
		m_comp.set_view_type(SINGLE_DSP, m_channel_type);
		m_eq.set_view_type(SINGLE_DSP, m_channel_type);
	}
	else {
		m_comp.set_view_type(view_type, m_channel_type);
		m_eq.set_view_type(view_type, m_channel_type);
	}
}

void ODspLayout::set_ref_index(int index, Gtk::Window* wnd) {
	selection=index;
    m_comp.set_ref_index(index, wnd);
	m_eq.set_ref_index(index, wnd);
}

void ODspLayout::set_sensitive(bool val) {
	m_eq.set_sensitive(val);
	m_comp.set_sensitive(val);
}
